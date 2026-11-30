"""Convert the latest complete Elecrow RAM-trial profile frame to test JSON."""
import argparse
import csv
import json
import logging
from pathlib import Path
from uuid import UUID

LOG = logging.getLogger(__name__)
ATTRS = ("endurance", "perception", "constitution", "strength", "intelligence")
CAUSES = ("", "Starvation", "Dehydration", "Old age", "Fatal birth",
          "Disease", "Parent childbirth")
PURPOSES = ("None", "Gatherer", "Builder", "Inventor")
# First five action enum values are stable; optional actions are not guessed.
ACTIONS = ("Idle", "Moving", "Eating", "Drinking", "Providing care")


def uint(value):
    if not value.isascii() or not value.isdecimal() or str(int(value)) != value:
        raise ValueError("Invalid unsigned decimal")
    number = int(value)
    if number > 2**64 - 1:
        raise ValueError("Integer out of range")
    return number


def pixel(row, tick):
    if len(row) != 24:
        raise ValueError("Incorrect profile width")
    _, ident, name, born, observed, cause, parent1, parent2, purpose, action, *tail = row
    ident, born, observed, cause, parent1, parent2, purpose, action = map(
        uint, (ident, born, observed, cause, parent1, parent2, purpose, action))
    if not ident or not name or not born <= observed <= tick or cause >= len(CAUSES):
        raise ValueError("Invalid profile lifetime")
    if not cause and observed != tick:
        raise ValueError("Living profile tick mismatch")
    stats = {}
    for i, key in enumerate(ATTRS):
        a, b = tail[4+2*i:6+2*i]
        if a == b == "":
            stats[key] = None
        elif max(uint(a), uint(b)) <= 100:
            stats[key] = {"birth_score": int(a), "effective_score": int(b)}
        else:
            raise ValueError("Attribute out of range")
    needs = dict(zip(("health", "hunger", "thirst", "fatigue"), map(uint, tail[:4])))
    if max(needs.values()) > 100 or (ident <= 2 and cause):
        raise ValueError("Invalid condition or founder death")
    result = dict(citizen_id=str(ident), name=name, birth_tick=str(born),
                  observed_tick=str(observed), founder_flag=ident <= 2, alive=not cause,
                  primary_purpose=PURPOSES[purpose] if purpose < len(PURPOSES) else None,
                  activity=ACTIONS[action] if not cause and action < len(ACTIONS) else None,
                  attributes=stats, current_condition=needs,
                  parents=[str(p) for p in (parent1, parent2) if p],
                  accomplishments=None, technology_finds=[])
    if cause:
        result.update(death_tick=str(observed), death_cause=CAUSES[cause])
    return result


def finish(frame, world_id):
    tick, seed, calendar, living, dead, discoveries = frame["meta"]
    people = frame["people"]
    index = {p["citizen_id"]: p for p in people}
    if (len(index) != len(people) or sum(p["alive"] for p in people) != living
            or len(people) != living + dead or len(frame["finds"]) != discoveries):
        raise ValueError("Frame counts do not reconcile")
    events = []
    seen = set()
    for ordinal, owner, when, title in frame["finds"]:
        if ordinal in seen or owner not in index:
            raise ValueError("Invalid discovery identity")
        p = index[owner]
        if not int(p["birth_tick"]) <= when <= int(p["observed_tick"]):
            raise ValueError("Discovery outside lifetime")
        seen.add(ordinal)
        eid = str(2 * ordinal + 1)
        events.append(dict(event_id=eid, tick=str(when), type="discovery",
                           technology_id=f"trial-ordinal-{ordinal}", title=title, subject_ids=[owner]))
        p["technology_finds"].append(eid)
    for p in people:
        if any(parent not in index or int(parent) >= int(p["citizen_id"]) for parent in p["parents"]):
            raise ValueError("Missing parent")
        if not p["alive"]:
            events.append(dict(event_id=str(2 * int(p["citizen_id"])), tick=p["death_tick"],
                               type="death", title=p["name"] + " — " + p["death_cause"],
                               subject_ids=[p["citizen_id"]]))
    return dict(schema_version=1, world_id=str(world_id), tick=str(tick),
                ticks_per_year=str(calendar), is_test=True, sync_status="trial_snapshot",
                history_complete=False, people=people, events=events)


def latest(lines, world_id):
    frame = result = None
    for line in lines:
        if "TRIAL_AUTO_START" in line or line.startswith("PIXEL_FRAME_UNAVAILABLE_V1"):
            frame = result = None
            continue
        if not line.startswith("PIXEL_"):
            continue
        try:
            row = next(csv.reader([line.strip()], strict=True))
            kind = row[0]
            if kind == "PIXEL_FRAME_V1":
                meta = tuple(map(uint, row[1:]))
                if len(meta) != 6 or not meta[2] or meta[3]+meta[4] > 128:
                    raise ValueError("Invalid frame header")
                frame = {"meta": meta, "people": [], "finds": []}
                result = None
            elif frame is not None and kind == "PIXEL_V1":
                frame["people"].append(pixel(row, frame["meta"][0]))
            elif frame is not None and kind == "PIXEL_DISCOVERY_V1":
                _, ordinal, owner, when, title = row
                frame["finds"].append((uint(ordinal), str(uint(owner)), uint(when), title))
            elif frame is not None and kind == "PIXEL_FRAME_END_V1":
                if len(row) != 2 or uint(row[1]) != frame["meta"][0]:
                    raise ValueError("Frame footer mismatch")
                result = finish(frame, world_id)
                frame = None
            else:
                frame = result = None
        except (ValueError, csv.Error, IndexError) as exc:
            LOG.warning("Rejected trial frame: %s", exc)
            frame = result = None
    if result is None:
        raise ValueError("No complete latest frame; do not publish stale data")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--world-id", type=UUID, required=True,
                        help="Unique operator-assigned test UUID for this boot only")
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO)
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
            data = latest(stream, args.world_id)
        with args.output.open("x", encoding="utf-8") as stream:
            json.dump(data, stream, indent=2)
        LOG.info("Exported %s actual test profiles at tick %s", len(data["people"]), data["tick"])
        return 0
    except (OSError, ValueError):
        LOG.exception("Trial export failed")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
