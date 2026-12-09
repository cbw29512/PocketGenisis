"""Export a completed experimental world to a local read-only JSON snapshot."""
import argparse
import fcntl
import json
import logging
import os
import re
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from uuid import UUID

from observatory_evidence import SPECIES, HAZARD_CAUSES, directory, final_row, hall_of_fame, metrics, uint
from observatory_buildings import building_history
from observatory_world_events import read_world_events

WORLD = ("living", "peak", "births", "deaths", "pregnancies", "under2_deaths",
         "starvation", "dehydration", "old_age", "childbirth", "disease",
         "parental_childbirth", "infants", "children", "adolescents", "adults",
         "elders", "food", "water", "wildlife", "fish", "discoveries")
ECONOMY = ("completed_sites", "huts", "fields", "stored_food", "food_deposited",
           "food_withdrawn", "food_spoiled", "crop_harvests", "crop_food",
           "crop_water", "crop_distributed", "irrigation_water", "managed_animals",
           "livestock_meat")
OPTIONAL = ("mortal_farm_tasks", "observed_farm_lessons", "seed_delivered",
            "reserve_target", "drying_pending", "dried_food", "drying_fuel",
            "portable_gathered_food", "portable_consumed_food", "portable_spoiled_food")


def build_snapshot(folder, world_id, revision=None):
    world_id = str(UUID(world_id))
    marker = folder.parent.parent / "source-revision.txt"
    if marker.exists():
        recorded = marker.read_text().strip()
        if revision and revision != recorded:
            raise ValueError("Revision does not match recorded run")
        revision = recorded
    if not revision or not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("Exact source revision required")
    if (folder / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("Run did not exit successfully")
    final = final_row(folder / "world.csv", (*WORLD, "status", "accepted_seed"))
    if final["status"] != "complete":
        raise ValueError("Only completed civilization runs are supported")
    tick = uint(final["tick"], "tick")
    summary = metrics(final, WORLD)
    # Hazard totals are optional by compiled profile, distinct from stock.
    hazard_fields = tuple(k for k in HAZARD_CAUSES.values() if k in final)
    if hazard_fields:
        summary.update(metrics(final, hazard_fields))
    if "created" in final or "genesis_count" in final:
        if not {"created", "genesis_count"} <= final.keys():
            raise ValueError("Incomplete Genesis population accounting")
        summary.update(metrics(final, ("created", "genesis_count")))
    economy = metrics(final_row(folder / "world.services.csv", ECONOMY, tick),
                      ECONOMY, OPTIONAL)
    ecological = metrics(final_row(folder / "world.ecology.csv", SPECIES, tick), SPECIES)
    if sum(ecological[k] for k in SPECIES[:-1]) != summary["wildlife"] or ecological["fish"] != summary["fish"]:
        raise ValueError("Ecology does not reconcile with world snapshot")
    if summary["births"] + summary.get("created", 0) + 2 != summary["living"] + summary["deaths"]:
        raise ValueError("Population does not reconcile")
    people = directory(folder / "world.pixels.csv", tick, summary)
    hall = hall_of_fame(folder / "world.hall.csv", tick, people, summary["discoveries"])
    world_events = read_world_events(folder / "world.world-events.csv", world_id, tick, 43200)
    buildings, building_events = building_history(
        folder / "world.buildings.csv", folder / "world.building-samples.csv",
        folder / "world.building-counts.csv", world_id, tick, people=people)
    for event in building_events:
        event_tick = int(event["tick"])  # The event parser has already validated this uint64.
        for field in ("builder_id", "repairer_id"):
            actor = event[field]
            if actor is None:
                continue
            person = people.get(actor)
            if person is None:
                raise ValueError("Building event references an unknown Pixel")
            if person["birth_tick"] > event_tick:
                raise ValueError("Building event references a Pixel before birth")
            death_tick = person["death_tick"]
            if death_tick is not None and death_tick < event_tick:
                raise ValueError("Building event references a Pixel after death")
    for building in buildings:
        for field in ("active_builder_id", "last_repairer_id", "manager_id"):
            actor = building[field]
            if actor is not None and actor not in people:
                raise ValueError("Building sample references an unknown Pixel")
            if field in ("active_builder_id", "manager_id") and actor is not None:
                if people[actor]["death_tick"] is not None:
                    raise ValueError("Living building responsibility references a deceased Pixel")
        if building["manager_id"] is not None:
            manager = people[building["manager_id"]]
            if manager["birth_tick"] > int(building["manager_since_tick"]):
                raise ValueError("Building manager was assigned before Pixel birth")
        if any(actor not in people for actor in building["contributor_ids"]):
            raise ValueError("Building history references an unknown contributor")
    summary["construction_sites"] = {
        "total": len(buildings),
        "by_stage": {stage: sum(b["stage"] == stage for b in buildings)
                     for stage in ("building", "complete", "abandoned")},
        "by_kind": {kind: sum(b["building_kind"] == kind for b in buildings)
                    for kind in sorted({b["building_kind"] for b in buildings})},
    }
    return {
        "manifest": {
            "schema_version": 1, "world_id": world_id, "naming_version": 1,
            "rules_revision": revision, "tick": tick, "ticks_per_year": 43200,
            "snapshot_id": f"{world_id}:{tick}",
            "published_at_utc": datetime.now(timezone.utc).isoformat(),
            "status": "ended", "world_kind": "experimental",
            "qualified_history_scope": "complete_bounded_lab_run",
            "building_history_scope": "construction_and_recorded_shelter_repairs",
            "accepted_seed": str(uint(final["accepted_seed"], "seed", (1 << 64) - 1)),
        },
        "summary": summary, "economy": economy, "ecology": ecological,
        "pixels": sorted(people.values(), key=lambda p: int(p["pixel_id"])),
        "buildings": buildings, "building_events": building_events,
        "hall_of_fame": hall, "world_events": world_events,
    }


def publish(snapshot, output):
    # Serialize local publishers, never the simulation. Check and replace
    # under the same lock so competing publishers cannot roll back a tick.
    if output.suffix != ".json":
        raise ValueError("Destination must be a JSON file")
    output.parent.mkdir(parents=True, exist_ok=True)
    lock = output.with_name(output.name + ".lock")
    fd = os.open(lock, os.O_CREAT | os.O_RDWR | os.O_NOFOLLOW, 0o600)
    with os.fdopen(fd, "r+b") as stream:
        fcntl.flock(stream.fileno(), fcntl.LOCK_EX)
        if output.is_symlink():
            raise ValueError("Refusing symlink publication destination")
        _publish_locked(snapshot, output)


def _publish_locked(snapshot, output):
    # A failed validation or write never destroys the last valid publication.
    if output.exists():
        old = json.loads(output.read_text())
        previous = old["manifest"]
        current = snapshot["manifest"]
        if (previous["world_id"] != current["world_id"] or
                previous["rules_revision"] != current["rules_revision"] or
                int(previous["tick"]) > int(current["tick"])):
            raise ValueError("Refusing different world/revision or older tick")
        # A local live publisher may never replace a different source run,
        # or replace a completed snapshot with an incompatible schema.
        for key in ("schema_version", "world_kind", "qualified_history_scope",
                    "accepted_seed", "requested_seed", "profile_identity"):
            if previous.get(key) != current.get(key):
                raise ValueError(f"Publication identity mismatch: {key}")
        if previous["tick"] == current["tick"]:
            def stable(value):
                return {**value, "manifest": {
                    k: v for k, v in value["manifest"].items()
                    if k != "published_at_utc"}}
            if stable(old) != stable(snapshot):
                raise ValueError("Conflicting publication at the same tick")
            return  # Exact retransmission is idempotent.
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8",
                                         dir=output.parent, delete=False) as file:
            temp = Path(file.name)
            json.dump(snapshot, file, ensure_ascii=True, allow_nan=False, separators=(",", ":"))
            file.write("\n")
            file.flush()
            os.fsync(file.fileno())
        os.replace(temp, output)
        # Persist the directory entry as well as the file contents.
        directory_fd = os.open(output.parent, os.O_RDONLY | os.O_DIRECTORY)
        try:
            os.fsync(directory_fd)
        finally:
            os.close(directory_fd)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--world-id", required=True)
    parser.add_argument("--revision")
    args = parser.parse_args()
    try:
        snapshot = build_snapshot(args.run, args.world_id, args.revision)
        publish(snapshot, args.output)
        logging.info("Published experimental tick=%s to %s",
                     snapshot["manifest"]["tick"], args.output)
    except Exception:
        logging.exception("Snapshot rejected; previous publication retained")
        raise SystemExit(1)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    main()
