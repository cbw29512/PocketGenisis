"""Incremental, read-only publisher of aligned research Pixel records."""
import argparse
import base64
import csv
import gzip
import json
import logging
import os
from pathlib import Path
import time
from urllib.request import Request, build_opener
from uuid import NAMESPACE_URL, uuid5

from website.annual_publisher import NoRedirect
from website.research_records import REVISION, assemble, project
from website.ticker_publisher import latest_row, snapshot

LOG = logging.getLogger(__name__)
ENDPOINT = "https://pocketgenesis.netlify.app/api/research"
MAX_WIRE = 2_000_000
MAX_JSON = 24_000_000


class Cursor:
    """Read complete appended records once; never consume a future or partial row."""
    def __init__(self, path):
        self.path = path
        self.offset = 0
        self.header = None
        self.identity = None
        self.last_tick = 0

    def advance(self, target, accept, samples=False):
        with self.path.open("rb") as stream:
            stat = os.fstat(stream.fileno())
            identity = (stat.st_dev, stat.st_ino)
            if self.identity is not None and (self.identity != identity or stat.st_size < self.offset):
                raise ValueError("Evidence replaced or truncated; restart reader")
            self.identity = identity
            if self.header is None:
                line = stream.readline()
                if not line.endswith(b"\n"):
                    return
                header = next(csv.reader([line.decode()]))
                # The fast prefix scanner is valid only for the engine CSV layout.
                expected = ["tick", "event"] if samples else ["tick", "event_kind"]
                if header[:2] != expected:
                    raise ValueError(f"Unexpected evidence header in {self.path.name}")
                self.header = header
                self.offset = stream.tell()
            stream.seek(self.offset)
            while True:
                line = stream.readline()
                if not line.endswith(b"\n"):
                    break
                prefix = line.split(b",", 2)
                tick = int(prefix[0])
                if tick < self.last_tick:
                    raise ValueError("Evidence tick regressed")
                if tick > target:
                    break
                # Intermediate samples are redundant; births/deaths never skipped.
                if not (samples and tick < target and prefix[1] == b"sample"):
                    values = next(csv.reader([line.decode()], strict=True))
                    if len(values) != len(self.header):
                        raise ValueError("Malformed evidence row")
                    accept(dict(zip(self.header, values)))
                self.last_tick = tick
                self.offset = stream.tell()


class Reader:
    def __init__(self, folder, seed):
        self.folder, self.seed = folder, seed
        self.people, self.discoveries = {}, {}
        stem = folder / f"seed-{seed}-natural"
        self.pixels = Cursor(stem.with_suffix(".pixels.csv"))
        self.events = Cursor(stem.with_suffix(".events.csv"))
        self.population = stem.with_suffix(".csv")
        self.world = str(uuid5(NAMESPACE_URL, f"pocketgenesis:{folder.name}:{seed}"))

    def person(self, row):
        value = project(row)
        ident = value["citizen_id"]
        old = self.people.get(ident)
        if old and (not old["alive"] or old["birth_tick"] != value["birth_tick"]
                    or old["parents"] != value["parents"] or old["name"] != value["name"]):
            raise ValueError("Individual identity or history changed")
        self.people[ident] = value

    def event(self, row):
        if row["event_kind"] == "3":  # discovered, not learned or taught
            tech = row["technology"]
            if tech in self.discoveries:
                raise ValueError("Duplicate first discovery")
            self.discoveries[tech] = row

    def poll(self):
        stats = snapshot(self.folder, self.seed)
        if stats is None or stats["status"] == "start":
            return None
        if stats["revision"] != REVISION:
            raise ValueError("Unqualified evidence schema")
        row = latest_row(self.population)
        if int(row["tick"]) != stats["tick"]:
            return None
        self.pixels.advance(stats["tick"], self.person, samples=True)
        self.events.advance(stats["tick"], self.event)
        if len(self.discoveries) != int(row["discoveries"]):
            return None
        return assemble(self.people, self.discoveries, stats, self.world)


def encode(data):
    raw = json.dumps(data, separators=(",", ":"), ensure_ascii=True).encode()
    if len(raw) > MAX_JSON:
        raise ValueError("Research snapshot exceeds decoded limit")
    body = json.dumps({"encoding": "gzip-base64",
                       "payload": base64.b64encode(gzip.compress(raw, compresslevel=3, mtime=0)).decode()},
                      separators=(",", ":")).encode()
    if len(body) > MAX_WIRE:
        raise ValueError("Research snapshot exceeds transport limit")
    return body


def publish(data, token):
    req = Request(ENDPOINT, data=encode(data), method="POST",
                  headers={"Authorization": "Bearer " + token, "Content-Type": "application/json"})
    with build_opener(NoRedirect()).open(req, timeout=45) as response:
        ack = json.loads(response.read(4097))
    if ack.get("status") not in ("published", "already_published") or ack.get("tick") != data["tick"]:
        raise ValueError("Research snapshot not acknowledged")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--seed", type=int, required=True)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--follow", action="store_true")
    args = parser.parse_args()
    token = os.getenv("PG_LAB_TOKEN", "")
    if not args.dry_run and len(token) < 32:
        parser.error("PG_LAB_TOKEN required")
    logging.basicConfig(level=logging.INFO)
    reader = Reader(args.folder, args.seed)
    last = None
    try:
        while True:
            data = reader.poll()
            if data and data["tick"] != last:
                if args.dry_run:
                    LOG.info("Aligned tick %s: %s people, %s events, %s transport bytes",
                             data["tick"], len(data["people"]), len(data["events"]), len(encode(data)))
                else:
                    try:
                        publish(data, token)
                    except (OSError, ValueError):
                        LOG.exception("Upload failed; retry next poll")
                        if not args.follow:
                            return 1
                        time.sleep(120)
                        continue
                    LOG.info("Published tick %s: %s people", data["tick"], len(data["people"]))
                last = data["tick"]
            if not args.follow or (data and data["research"]["status"] != "sample"):
                return 0 if last is not None else 1
            time.sleep(120)
    except KeyboardInterrupt:
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Research reader stopped; simulation unchanged")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
