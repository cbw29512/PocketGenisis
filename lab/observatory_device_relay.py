"""Receive-only durable collector for the device's PG_METRICS_V1 serial lines.

The operator supplies the expected UUID and experimental/official mode.
No commands, serial writes or network listener. Unsigned ingress is
experimental only. Official ingress uses observatory_capture_auth.
"""
import argparse
import json
import logging
from contextlib import closing
import sqlite3
import sys
from datetime import datetime, timezone
from pathlib import Path
from uuid import UUID

from observatory_evidence import uint

LOG = logging.getLogger(__name__)
PREFIX = b"PG_METRICS_V1 "
MAX_LINE = 1040  # 1024-byte C++ buffer plus prefix and newline.
MAX_U64 = (1 << 64) - 1
STRINGS = ("tick", "checkpoint_generation", "lost_gestations",
           "food", "water", "wood", "stone")
COUNTS = ("founder_count", "living_descendants", "recorded_deaths",
          "recorded_live_births", "fatal_births", "active_pregnancies", "unknown_deaths")
KEYS = set(STRINGS + COUNTS + ("schema_version", "rules_version", "world_id",
                              "official", "history_scope", "life_stages", "death_causes"))


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate telemetry field")
        result[key] = value
    return result


def count(value):
    if type(value) is not int or not 0 <= value <= 0xffffffff:
        raise ValueError("Invalid telemetry count")
    return value


def decode(line, expected, official):
    if len(line) > MAX_LINE or not line.startswith(PREFIX) or not line.endswith(b"\n"):
        raise ValueError("Invalid telemetry framing")
    obj = json.loads(line[len(PREFIX):], object_pairs_hook=unique_object)
    if not isinstance(obj, dict) or set(obj) != KEYS:
        raise ValueError("Invalid telemetry fields")
    if (type(obj["schema_version"]) is not int or obj["schema_version"] != 1
            or not count(obj["rules_version"]) or obj["history_scope"] != "resident"
            or type(obj["official"]) is not bool or obj["official"] != official
            or obj["world_id"] != expected.hex or expected.version != 4):
        raise ValueError("Foreign telemetry identity or schema")
    for key in STRINGS:
        if str(uint(obj[key], key, MAX_U64)) != obj[key]:
            raise ValueError("Noncanonical telemetry integer")
    if obj["checkpoint_generation"] == "0":
        raise ValueError("Invalid checkpoint generation")
    for key in COUNTS:
        count(obj[key])
    for key, size in (("life_stages", 5), ("death_causes", 6)):
        if not isinstance(obj[key], list) or len(obj[key]) != size:
            raise ValueError("Invalid telemetry vector")
        for value in obj[key]:
            count(value)
    if (obj["founder_count"] != 2
            or sum(obj["life_stages"]) != obj["living_descendants"]
            or sum(obj["death_causes"]) + obj["unknown_deaths"] != obj["recorded_deaths"]
            or obj["fatal_births"] != obj["death_causes"][3]
            or obj["recorded_live_births"] > obj["living_descendants"] + obj["recorded_deaths"] - obj["fatal_births"]):
        raise ValueError("Resident telemetry totals disagree")
    return obj


def ingest(db, obj, *, authenticated=False):
    if obj["official"] and not authenticated:
        raise ValueError("Official ingress requires authenticated capture")
    # Fixed-width decimal keys preserve uint64 ordering without SQLite
    # signed-int truncation. All accepted snapshots are immutable.
    generation = obj["checkpoint_generation"].zfill(20)
    tick = obj["tick"].zfill(20)
    body = json.dumps(obj, sort_keys=True, separators=(",", ":"), allow_nan=False)
    stamp = datetime.now(timezone.utc).isoformat()
    with closing(sqlite3.connect(db, timeout=5, isolation_level=None)) as conn:
        conn.execute("PRAGMA synchronous=FULL")
        conn.execute("CREATE TABLE IF NOT EXISTS frames (generation TEXT PRIMARY KEY, "
                     "tick TEXT NOT NULL, body TEXT NOT NULL, received_at TEXT NOT NULL)")
        conn.execute("CREATE TABLE IF NOT EXISTS authenticated_frames (generation TEXT PRIMARY KEY)")
        conn.execute("BEGIN IMMEDIATE")
        try:
            latest = conn.execute("SELECT generation,tick,body FROM frames ORDER BY generation DESC LIMIT 1").fetchone()
            if latest:
                prior = json.loads(latest[2])
                if any(prior[k] != obj[k] for k in ("world_id", "official", "rules_version", "schema_version")):
                    raise ValueError("Collector belongs to another world or ruleset")
                prior_authenticated = conn.execute(
                    "SELECT 1 FROM authenticated_frames WHERE generation=?", (latest[0],)).fetchone()
                if bool(prior_authenticated) != authenticated:
                    raise ValueError("Cannot mix authenticated and unsigned capture histories")
                duplicate = conn.execute("SELECT body FROM frames WHERE generation=?", (generation,)).fetchone()
                if duplicate:
                    if duplicate[0] != body:
                        raise ValueError("Conflicting checkpoint delivery")
                    conn.commit()
                    return "duplicate"
                if generation < latest[0] or tick < latest[1]:
                    raise ValueError("Regressive checkpoint delivery")
            conn.execute("INSERT INTO frames VALUES (?,?,?,?)", (generation, tick, body, stamp))
            if authenticated:
                conn.execute("INSERT INTO authenticated_frames VALUES (?)", (generation,))
            conn.commit()
            return "accepted"
        except Exception:
            conn.rollback()
            raise


def latest(db):
    # Read-only open: querying cannot create or mutate the collector.
    with closing(sqlite3.connect(Path(db).resolve().as_uri() + "?mode=ro", uri=True)) as conn:
        row = conn.execute("SELECT generation,tick,body,received_at FROM frames "
                           "ORDER BY generation DESC LIMIT 1").fetchone()
        if row is None:
            raise LookupError("No accepted telemetry")
        return {"scope": "received_resident_checkpoint_not_complete_lifetime_history",
                "received_at_utc": row[3], "transport_status": "unknown",
                "telemetry": json.loads(row[2])}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("--world-id", type=UUID, required=True)
    parser.add_argument("--official", action="store_true")
    args = parser.parse_args()
    try:
        if args.official:
            raise ValueError("Use authenticated capture ingress for official telemetry")
        while (line := sys.stdin.buffer.readline(MAX_LINE + 1)):
            if len(line) > MAX_LINE:
                raise ValueError("Oversized capture line")
            if not line.startswith(PREFIX):
                continue  # Ignore unrelated bounded device log lines.
            result = ingest(args.database, decode(line, args.world_id, args.official))
            LOG.info("Telemetry %s", result)
        return 0
    except (OSError, ValueError, sqlite3.Error, TypeError, LookupError):
        LOG.exception("Telemetry refused; committed frames retained")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
