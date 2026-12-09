"""Publish an explicitly approved, detached resident telemetry projection.

Only authenticated collector rows enter this export. No simulation files,
raw frames, seed, credentials, private paths or network listener. The
destination is a distinct staging directory for a future static host.
"""
import argparse
import json
import logging
import sqlite3
from contextlib import closing
from datetime import datetime, timezone
from pathlib import Path
from uuid import UUID

from observatory_device_relay import COUNTS, STRINGS
from observatory_snapshot import publish

LOG = logging.getLogger(__name__)
MAX_HISTORY = 100
METRICS = COUNTS + tuple(k for k in STRINGS if k not in ("tick", "checkpoint_generation")) + (
    "life_stages", "death_causes")


def projection(db, expected, official, limit=MAX_HISTORY):
    if not 1 <= limit <= MAX_HISTORY:
        raise ValueError("Invalid history limit")
    with closing(sqlite3.connect(Path(db).resolve().as_uri() + "?mode=ro", uri=True)) as conn:
        conn.execute("BEGIN")
        rows = conn.execute(
            "SELECT f.generation,f.tick,f.body,f.received_at,a.generation FROM frames f "
            "LEFT JOIN authenticated_frames a ON a.generation=f.generation "
            "ORDER BY f.generation DESC LIMIT ?", (limit,)).fetchall()
        if not rows:
            raise LookupError("No accepted checkpoint evidence")
        history = []
        rules = None
        for gen, tick, body, received, verified in rows:
            obj = json.loads(body)
            if (verified != gen or obj["world_id"] != expected.hex
                    or obj["official"] is not official
                    or obj["history_scope"] != "resident"
                    or gen != obj["checkpoint_generation"].zfill(20)
                    or tick != obj["tick"].zfill(20)
                    or rules is not None and obj["rules_version"] != rules):
                raise ValueError("Unapproved or inconsistent projection source")
            rules = obj["rules_version"]
            history.append({"tick": obj["tick"], "checkpoint_generation": obj["checkpoint_generation"],
                            "received_at_utc": received,
                            "metrics": {k: obj[k] for k in METRICS}})
        history.reverse()
        current = history[-1]
        gaps = []
        for previous, after in zip(history, history[1:]):
            missing = int(after["checkpoint_generation"]) - int(previous["checkpoint_generation"]) - 1
            if missing:
                gaps.append({"after_generation": previous["checkpoint_generation"],
                             "before_generation": after["checkpoint_generation"],
                             "missing_generations": str(missing)})
    return {"manifest": {
                "schema_version": 4, "world_id": str(expected),
                "rules_revision": f"device-rules-{rules}",
                "tick": current["tick"], "checkpoint_generation": current["checkpoint_generation"],
                "world_kind": "official" if official else "experimental",
                "qualified_history_scope": "authenticated_capture_resident_only",
                "snapshot_id": f"{expected}:{current['checkpoint_generation']}",
                "published_at_utc": datetime.now(timezone.utc).isoformat(),
                "status": "last_received_checkpoint", "transport_status": "unknown",
                "received_at_utc": current["received_at_utc"]},
            "summary": current["metrics"], "history": history,
            "missing_generation_intervals": gaps,
            "history_limit": limit,
            "lifetime_history": None, "individual_biographies": None,
            "map": None, "chronicle": None}


def stage(db, directory, expected, official, *, approved=False, limit=MAX_HISTORY):
    if not approved:
        raise ValueError("Explicit projection approval required")
    source = db.resolve(strict=True)
    root = directory.resolve()
    # Never copy the collector database or publish inside its directory.
    if root == source.parent or root.is_relative_to(source.parent) or source.is_relative_to(root):
        raise ValueError("Publication and collector directories must be isolated")
    output = root / ("official.json" if official else "experimental.json")
    snapshot = projection(source, expected, official, limit)
    publish(snapshot, output)
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--world-id", required=True, type=UUID)
    parser.add_argument("--official", action="store_true")
    parser.add_argument("--approve-projection", action="store_true")
    args = parser.parse_args()
    try:
        output = stage(args.database, args.directory, args.world_id, args.official,
                       approved=args.approve_projection)
        LOG.info("Staged approved resident projection: %s", output.name)
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError, sqlite3.Error):
        LOG.exception("Projection rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
