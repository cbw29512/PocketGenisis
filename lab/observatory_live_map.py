"""Bounded current-map projection of a published experimental checkpoint.

Only final recorded living Pixels and structures are included. The current
map is not a full historical audit and does not infer terrain or conditions.
"""
import argparse
import json
import logging
from pathlib import Path

from observatory_evidence import rows, uint, pixel_id, final_row
from observatory_building_events import KINDS, optional_uint
from observatory_segment_prefix import committed_prefix
from observatory_live_checkpoint import committed_checkpoint

LOG = logging.getLogger(__name__)
MAX_U64 = (1 << 64) - 1
PIXEL_FIELDS = ("tick", "event", "pixel_id", "name_v1", "birth_tick",
                "x", "y", "health", "death_cause")
SITE_FIELDS = ("tick", "building_local_id", "building_kind", "site_slot",
               "tile", "x", "y", "started_tick", "finished_tick", "last_work_tick",
               "stage", "work", "required_work", "builder_id", "manager_id",
               "condition_percent", "occupied_beds", "bed_capacity")


def current_pixels(path, checkpoint):
    tick = checkpoint["tick"]
    limit = checkpoint["living_mortals"] + 2
    width, height = checkpoint["map_width"], checkpoint["map_height"]
    result = {}
    for row in rows(path, PIXEL_FIELDS):
        at = uint(row["tick"], "tick", MAX_U64)
        if at > tick:
            raise ValueError("Future Pixel sample")
        if at != tick or row["event"] != "sample":
            continue
        ident = pixel_id(row["pixel_id"])
        x, y = uint(row["x"], "x"), uint(row["y"], "y")
        health = uint(row["health"], "health", 100)
        if (not 1 <= int(ident) < int(checkpoint["next_pixel_id"])
                or ident in result or len(result) >= limit
                or x >= width or y >= height or not health
                or uint(row["death_cause"], "death cause")
                or uint(row["birth_tick"], "birth tick", MAX_U64) > tick
                or not row["name_v1"].endswith(f" #{ident}")):
            raise ValueError("Invalid or duplicate current Pixel sample")
        result[ident] = {"pixel_id": ident, "name": row["name_v1"],
                         "x": x, "y": y, "health": health,
                         "founder": ident in ("1", "2")}
    if len(result) != limit or not {"1", "2"} <= result.keys():
        raise ValueError("Current Pixel map and checkpoint census disagree")
    return result


def current_sites(path, counts, checkpoint, people):
    tick = checkpoint["tick"]
    width, height = checkpoint["map_width"], checkpoint["map_height"]
    total = uint(final_row(counts, ("site_count",), tick)["site_count"],
                 "site count", width * height)
    sites, slots = {}, set()
    for row in rows(path, SITE_FIELDS):
        at = uint(row["tick"], "tick", MAX_U64)
        if at > tick:
            raise ValueError("Future structure sample")
        if at != tick:
            continue
        ident = uint(row["building_local_id"], "structure id", MAX_U64)
        started = uint(row["started_tick"], "start tick", MAX_U64)
        finished = uint(row["finished_tick"], "finish tick", MAX_U64)
        last = uint(row["last_work_tick"], "work tick", MAX_U64)
        slot, tile, x, y = (uint(row[k], k) for k in ("site_slot", "tile", "x", "y"))
        work, required = (uint(row[k], k) for k in ("work", "required_work"))
        stage, kind = row["stage"], row["building_kind"]
        builder = optional_uint(row, "builder_id")
        manager = optional_uint(row, "manager_id")
        condition = optional_uint(row, "condition_percent", 100)
        occupied = optional_uint(row, "occupied_beds")
        capacity = optional_uint(row, "bed_capacity")
        if (not 0 < ident == started <= last <= tick
                or ident in sites or slot in slots or len(sites) >= total
                or x >= width or y >= height or tile != y * width + x
                or kind not in KINDS or not required or work > required
                or stage not in ("building", "complete", "abandoned")
                or (stage == "building" and (finished or work == required
                    or not builder or str(builder) not in people))
                or (stage != "building" and (not started <= last <= finished <= tick or builder))
                or (stage == "complete") != (work == required)
                or (manager and (stage != "complete" or str(manager) not in people))
                or ((occupied is None) != (capacity is None))
                or (capacity is not None and occupied > capacity)
                or (any(v is not None for v in (condition, occupied, capacity))
                    and (kind != "Shelter" or stage != "complete"))):
            raise ValueError("Invalid or duplicate current structure sample")
        slots.add(slot)
        sites[ident] = {"building_local_id": str(ident), "site_slot": slot,
                        "kind": kind, "stage": stage, "x": x, "y": y,
                        "work": work, "required_work": required,
                        "condition_percent": condition, "occupied_beds": occupied,
                        "bed_capacity": capacity,
                        "builder_id": str(builder) if builder else None,
                        "manager_id": str(manager) if manager else None}
    if len(sites) != total:
        raise ValueError("Current structure map and count boundary disagree")
    return [sites[key] for key in sorted(sites)]


def live_map(root):
    checkpoint = committed_checkpoint(root)
    tick = checkpoint["tick"]
    info, segments = committed_prefix(root, tick,
        ("pixels", "building-samples", "building-counts"), terminal_only=True)
    if any(info[k] != checkpoint[k] for k in
           ("accepted_seed", "requested_seed", "profile_identity", "source_revision")):
        raise ValueError("Map source identity mismatch")
    prefix = segments[-1][2] / f"seed-{info['requested_seed']}"
    people = current_pixels(Path(str(prefix) + ".pixels.csv"), checkpoint)
    sites = current_sites(Path(str(prefix) + ".building-samples.csv"),
                          Path(str(prefix) + ".building-counts.csv"), checkpoint, people)
    return {"checkpoint": checkpoint, "scope": "recorded_current_experimental_map",
            "pixels": [people[key] for key in sorted(people, key=int)],
            "buildings": sites, "terrain": None, "status_colors": None}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(live_map(args.root), sort_keys=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Live map rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
