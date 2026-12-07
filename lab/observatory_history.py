"""Read-only historical queries over a validated, completed lab snapshot."""
import argparse
import json
import logging
from pathlib import Path

from observatory_evidence import DEATH_CAUSES, biological_age_ticks
from observatory_snapshot import build_snapshot

LOG = logging.getLogger(__name__)


def lifetime(snapshot, ident):
    """Return known lifetime facts; do not treat latest location as past location."""
    people = {p["pixel_id"]: p for p in snapshot["pixels"]}
    p = people.get(str(ident))
    if p is None:
        raise ValueError("Pixel identity absent from verified history")
    end = snapshot["manifest"]["tick"]
    death = p["death_tick"]
    return {
        "world_id": snapshot["manifest"]["world_id"],
        "history_through_tick": end,
        "pixel": p,
        "age_ticks_at_death_or_snapshot": biological_age_ticks(
            p, end if death is None else death, snapshot["manifest"].get("ticks_per_year", 43200)),
        "death_cause_name": DEATH_CAUSES[p["death_cause"]] if death is not None else None,
        "children": sorted((q["pixel_id"] for q in people.values()
                            if p["pixel_id"] in q["parent_ids"]), key=int),
        "recorded_achievements": [r for r in snapshot["hall_of_fame"]
                                  if r["pixel_id"] == p["pixel_id"]],
        "recorded_building_events": [r for r in snapshot["building_events"]
                                     if p["pixel_id"] in (r["builder_id"], r["repairer_id"])],
        "location_scope": "last_recorded_location_only",
        "history_scope": "available_verified_lifetime_and_attributed_records",
    }


def interval(snapshot, start, end):
    """Cohort alive at end of start tick, followed through end of end tick."""
    limit = snapshot["manifest"]["tick"]
    if not 0 <= start <= end <= limit:
        raise ValueError("Interval outside verified history")
    cohort, survived, died, new_identities = [], [], [], []
    for p in snapshot["pixels"]:
        born, death, ident = p["birth_tick"], p["death_tick"], p["pixel_id"]
        if start < born <= end:
            # Includes fatal deliveries, not necessarily live births.
            new_identities.append(ident)
        if born > start or (death is not None and death <= start):
            continue
        cohort.append(ident)
        if death is None or death > end:
            survived.append(ident)
        else:
            died.append({"pixel_id": ident, "death_tick": death,
                         "death_cause": DEATH_CAUSES[p["death_cause"]]})
    if len(cohort) != len(survived) + len(died):
        raise ValueError("Interval cohort does not reconcile")
    return {
        "world_id": snapshot["manifest"]["world_id"],
        "start_tick": start, "end_tick": end,
        "cohort_ids": cohort, "survivor_ids": survived, "deaths": died,
        "new_identity_ids": new_identities,
        "scope": "worldwide_temporal_cohort_not_disaster_attribution",
        "disaster_casualties": None,
        "disaster_survivors": None,
    }


def annual_event(snapshot, year):
    """Look up an evaluated annual event without inventing its consequences."""
    events = snapshot.get("world_events")
    if events is None:
        raise ValueError("Annual event evidence unavailable")
    for event in events:
        if event["year"] == year:
            return {"world_id": snapshot["manifest"]["world_id"],
                    "history_through_tick": snapshot["manifest"]["tick"],
                    "event": event,
                    "consequence_scope": "no_authoritative_participation_evidence"}
    raise ValueError("Annual event not present in recorded history")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    parser.add_argument("--world-id", required=True)
    parser.add_argument("--revision")
    commands = parser.add_subparsers(dest="command", required=True)
    person = commands.add_parser("pixel")
    person.add_argument("id", type=int)
    cohort = commands.add_parser("interval")
    cohort.add_argument("start", type=int)
    cohort.add_argument("end", type=int)
    event = commands.add_parser("event")
    event.add_argument("year", type=int)
    args = parser.parse_args()
    try:
        # Rebuild from original evidence rather than trusting arbitrary JSON.
        snapshot = build_snapshot(args.run, args.world_id, args.revision)
        if args.command == "pixel":
            result = lifetime(snapshot, args.id)
        elif args.command == "interval":
            result = interval(snapshot, args.start, args.end)
        else:
            result = annual_event(snapshot, args.year)
        print(json.dumps(result, ensure_ascii=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Historical query rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
