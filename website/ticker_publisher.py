"""Read-only NucBox research ticker; no access to simulation state or controls."""
import argparse
import csv
import json
import logging
import os
from pathlib import Path
import time
from urllib.request import Request, build_opener

from website.annual_publisher import NoRedirect

LOG = logging.getLogger(__name__)
ENDPOINT = "https://pocketgenesis.netlify.app/api/ticker"
COUNTERS = ("tick", "living", "births", "deaths", "infants", "children",
            "adolescents", "adults", "elders", "pregnancies")


def latest_row(path):
    # Read at most 64 KiB of tail, not an entire growing simulation history.
    with path.open("rb") as stream:
        header = stream.readline(4096)
        if not header.endswith(b"\n"):
            return None
        start = stream.tell()
        end = stream.seek(0, 2)
        offset = max(start, end - 65536)
        stream.seek(offset)
        tail = stream.read(end - offset).split(b"\n")
        if offset > start:
            tail = tail[1:]  # first record may be partial
        complete = tail[:-1]  # final record may be in flight
        if not complete:
            return None
        columns = next(csv.reader([header.decode()]))
        values = next(csv.reader([complete[-1].decode()]))
        if len(columns) != len(values):
            raise ValueError("Malformed population snapshot")
        return dict(zip(columns, values))


def snapshot(folder, seed):
    config = json.loads((folder / "manifest.json").read_text())
    if config["run_id"] != folder.name or "natural" not in config["sites"]:
        raise ValueError("Invalid experiment identity")
    row = latest_row(folder / f"seed-{seed}-natural.csv")
    if row is None:
        return None
    if int(row["requested_seed"]) != seed:
        raise ValueError("Seed mismatch")
    result = {"schema": 1, "source": "nucbox_research", "run_id": config["run_id"],
              "revision": config["source_revision"], "profile": config["profile"],
              "seed": seed, "target_ticks": config["target_ticks"],
              "ticks_per_year": config["ticks_per_year"], "status": row["status"],
              "founders": 2, **{key: int(row[key]) for key in COUNTERS}}
    if (result["living"] + result["deaths"] != result["births"] + 2
            or result["living"] != 2 + sum(result[k] for k in
                ("infants", "children", "adolescents", "adults", "elders"))):
        raise ValueError("Population totals do not reconcile")
    return result


def publish(value, token):
    body = json.dumps(value, separators=(",", ":")).encode()
    request = Request(ENDPOINT, data=body, method="POST", headers={
        "Authorization": "Bearer " + token, "Content-Type": "application/json"})
    with build_opener(NoRedirect()).open(request, timeout=15) as response:
        raw = response.read(4097)
        if len(raw) > 4096:
            raise ValueError("Oversized acknowledgment")
        ack = json.loads(raw)
    if ack.get("status") not in ("published", "already_published") or ack.get("tick") != value["tick"]:
        raise ValueError("Snapshot not acknowledged")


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
    previous = None
    try:
        while True:
            try:
                value = snapshot(args.folder, args.seed)
                if value is not None and value != previous:
                    if args.dry_run:
                        print(json.dumps(value), flush=True)
                    else:
                        publish(value, token)
                        LOG.info("Published seed %s tick %s", args.seed, value["tick"])
                    previous = value
                if not args.follow or (previous and previous["status"] != "sample"):
                    return 0 if previous else 1
            except (OSError, ValueError, KeyError, TypeError):
                LOG.exception("Ticker read/upload failed")
                if not args.follow:
                    return 1
            time.sleep(60)
    except KeyboardInterrupt:
        LOG.info("Publisher stopped; simulation unchanged")
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
