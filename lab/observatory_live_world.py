"""Read-only live host world summary from the committed segment statistics."""
import argparse
import json
import logging
from pathlib import Path

from observatory_evidence import final_row, uint, active_hazard_causes, DEATH_CAUSES, HAZARD_CAUSES
from observatory_live_checkpoint import committed_checkpoint
from observatory_segment_prefix import committed_prefix

LOG = logging.getLogger(__name__)
FIELDS = ("requested_seed", "accepted_seed", "cadence", "year", "living", "peak",
          "births", "deaths", "pregnancies", "lost_gestations", "food", "water",
          "wood", "stone", "wildlife", "fish", "discoveries", "stored_food",
          "crop_harvests", "rules_id", "mechanic_bits")
MAX_U64 = (1 << 64) - 1


def live_world(root, *, checkpoint=None):
    checkpoint = committed_checkpoint(root) if checkpoint is None else checkpoint
    through = checkpoint["tick"]
    if not through:
        raise ValueError("No committed positive-tick world statistics yet")
    info, segments = committed_prefix(root, through, ("years",), terminal_only=True)
    for key in ("accepted_seed", "requested_seed", "profile_identity", "source_revision"):
        if info[key] != checkpoint[key]:
            raise ValueError("Run identity changed during observation")
    cause_fields = {**DEATH_CAUSES,
                    **{code: HAZARD_CAUSES[code] for code in active_hazard_causes(info)}}
    fields = FIELDS + tuple(cause_fields.values())
    if "genesis_policy_version" in info:
        fields += ("created", "genesis_count")
    row = final_row(segments[-1][2] / f"seed-{info['requested_seed']}.years.csv", fields, through)
    values = {key: uint(row[key], key, MAX_U64) for key in fields}
    for key in ("requested_seed", "accepted_seed", "cadence", "rules_id", "mechanic_bits"):
        if row[key] != info[key]:
            raise ValueError("Foreign world statistics")
    if (values["living"] != checkpoint["living_mortals"] + 2
            or values["deaths"] != int(checkpoint["external_deaths"]) + int(checkpoint["resident_deaths"])
            or values["births"] + values.get("created", 0) != int(checkpoint["next_pixel_id"]) - 3
            or sum(values[name] for name in cause_fields.values()) != values["deaths"]
            or values["peak"] < values["living"]):
        raise ValueError("World statistics and checkpoint census disagree")
    # Retirement can move deaths between resident and external storage after
    # the segment summary; only the total must agree at that exact tick.
    return {"checkpoint": checkpoint, "status": "committed_snapshot",
            "scope": "local_experimental_world_not_public_or_official",
            "metrics": {key: str(value) for key, value in values.items()},
            "unsupported_death_causes": [name for code, name in HAZARD_CAUSES.items()
                                         if code not in cause_fields]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(live_world(args.root), sort_keys=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Live world summary rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
