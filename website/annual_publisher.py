"""Single-boot annual test publisher. No device control; SQLite is the retry queue."""
import argparse
import json
import logging
import os
import sqlite3
import time
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.parse import urlsplit
from uuid import UUID

from website.trial_follower import TrialFollower

LOG = logging.getLogger(__name__)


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
        for year, body in self.db.execute("SELECT year,body FROM reports WHERE sent=0 ORDER BY year").fetchall():
            result = send(body)
            if result.get("status") not in ("published", "already_published") or result.get("year") != str(year):
                raise ValueError("Report not acknowledged")
            with self.db:
                self.db.execute("UPDATE reports SET sent=1 WHERE year=?", (year,))
            LOG.info("Published year %s", year)


def sender(endpoint, token):
    def send(body):
        req = Request(endpoint, data=body.encode(), method="POST",
                      headers={"Authorization": "Bearer " + token, "Content-Type": "application/json"})
        with urlopen(req, timeout=15) as response:
            return json.loads(response.read(4096))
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
    parsed = urlsplit(args.endpoint)
    if not args.dry_run and (parsed.scheme != "https" or not parsed.hostname or len(token) < 32):
        parser.error("HTTPS endpoint and PG_REPORT_TOKEN required")
    archive = None
    try:
        archive = Archive(args.archive, args.world_id)
        follower = TrialFollower(args.log, args.world_id)
        send = sender(args.endpoint, token)
        while not follower.blocked:
            report = follower.poll()
            if report["status"] == "observed":
                archive.observe(report["snapshot"])
            if not args.dry_run and not follower.blocked:
                try:
                    archive.flush(send)
                except (OSError, ValueError):
                    LOG.exception("Upload failed; report remains queued")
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
