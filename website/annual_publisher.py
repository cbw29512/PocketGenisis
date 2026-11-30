"""Single-boot annual test publisher. No device control; SQLite is the retry queue."""
import argparse
import json
import logging
import os
import sqlite3
import time
from pathlib import Path
from urllib.request import Request, build_opener, HTTPRedirectHandler
from urllib.error import HTTPError
from urllib.parse import urlsplit
from uuid import UUID

from website.trial_follower import TrialFollower

LOG = logging.getLogger(__name__)
MAX_ACK_BYTES = 4096
MAX_BATCH = 16
MAX_RETRY_SECONDS = 300


class Archive:
    def __init__(self, path, world):
        self.db = sqlite3.connect(path)
        self.db.execute("CREATE TABLE IF NOT EXISTS reports (year INTEGER PRIMARY KEY, world TEXT NOT NULL, body TEXT NOT NULL, sent INTEGER NOT NULL DEFAULT 0)")
        self.world = str(world)
        if self.db.execute("SELECT 1 FROM reports WHERE world != ?", (self.world,)).fetchone():
            raise ValueError("Archive belongs to a different world")

    def observe(self, snapshot):
        if snapshot["world_id"] != self.world or not snapshot["is_test"]:
            raise ValueError("World mismatch")
        year = int(snapshot["tick"]) // int(snapshot["ticks_per_year"])
        latest = self.db.execute("SELECT MAX(year) FROM reports").fetchone()[0]
        if latest is not None and year <= latest:
            return False
        # Preserve the first observed state of each new year, not a made-up boundary.
        with self.db:
            self.db.execute("INSERT INTO reports(year,world,body) VALUES (?,?,?)",
                            (year, self.world, json.dumps(snapshot, separators=(",", ":"))))
        LOG.info("Archived observed year %s", year)
        return True

    def flush(self, send):
        # Only advance the durable cursor after the remote endpoint acknowledges.
        for year, body in self.db.execute(
                "SELECT year,body FROM reports WHERE sent=0 ORDER BY year LIMIT ?",
                (MAX_BATCH,)).fetchall():
            result = send(body)
            if not isinstance(result, dict) or result.get("status") not in ("published", "already_published") or result.get("year") != str(year):
                raise ValueError("Report not acknowledged")
            with self.db:
                self.db.execute("UPDATE reports SET sent=1 WHERE year=?", (year,))
            LOG.info("Published year %s", year)


class NoRedirect(HTTPRedirectHandler):
    """Never forward a bearer credential to a redirected destination."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def valid_endpoint(endpoint):
    try:
        parsed = urlsplit(endpoint)
        return (parsed.scheme == "https" and bool(parsed.hostname)
                and parsed.username is None and parsed.password is None
                and parsed.port in (None, 443)
                and parsed.path == "/api/annual"
                and not parsed.query and not parsed.fragment
                and not any(c.isspace() or ord(c) < 32 for c in endpoint))
    except ValueError:
        return False


def sender(endpoint, token, opener=None):
    if not valid_endpoint(endpoint) or len(token) < 32:
        raise ValueError("Valid HTTPS annual endpoint and token required")
    transport = opener if opener is not None else build_opener(NoRedirect())

    def send(body):
        req = Request(endpoint, data=body.encode(), method="POST",
                      headers={"Authorization": "Bearer " + token, "Content-Type": "application/json"})
        try:
            with transport.open(req, timeout=15) as response:
                raw = response.read(MAX_ACK_BYTES + 1)
                if len(raw) > MAX_ACK_BYTES:
                    raise ValueError("Acknowledgment exceeds size limit")
                return json.loads(raw)
        except HTTPError as exc:
            code = exc.code
            exc.close()
            raise OSError(f"Report endpoint returned HTTP {code}") from None

    return send


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--world-id", required=True, type=UUID)
    parser.add_argument("--archive", required=True, type=Path)
    parser.add_argument("--endpoint", required=True)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO)
    token = os.getenv("PG_REPORT_TOKEN", "")
    if not args.dry_run and (not valid_endpoint(args.endpoint) or len(token) < 32):
        parser.error("HTTPS endpoint and PG_REPORT_TOKEN required")
    archive = None
    try:
        archive = Archive(args.archive, args.world_id)
        follower = TrialFollower(args.log, args.world_id)
        send = None if args.dry_run else sender(args.endpoint, token)
        retry_at = 0.0
        delay = 5
        while not follower.blocked:
            report = follower.poll()
            if report["status"] == "observed":
                archive.observe(report["snapshot"])
            if send is not None and not follower.blocked and time.monotonic() >= retry_at:
                try:
                    archive.flush(send)
                    delay = 5
                except (OSError, ValueError):
                    LOG.warning("Upload failed; report remains queued; retry in %s seconds", delay)
                    retry_at = time.monotonic() + delay
                    delay = min(MAX_RETRY_SECONDS, delay * 2)
            time.sleep(5)
        LOG.error("Publisher stopped: %s", follower.reason)
        return 1
    except KeyboardInterrupt:
        LOG.info("Publisher stopped; archive retained")
        return 0
    except (OSError, ValueError, sqlite3.Error):
        LOG.exception("Publisher failed")
        return 1
    finally:
        if archive is not None:
            archive.db.close()


if __name__ == "__main__":
    raise SystemExit(main())
