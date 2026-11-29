"""Read-only Pixel biography from a single laboratory world evidence prefix."""
import argparse
import csv
import json
import logging
from pathlib import Path

YEAR = 43200
LOG = logging.getLogger("pixel-biography")


def rows(path):
    with path.open(newline="") as stream:
        yield from csv.DictReader(stream)


def biography(path, pixel):
    """No inferred action counts, occupations, relationship scores or causal links."""
    if pixel < 1:
        raise ValueError("Pixel ID must be positive")
    terminal = None
    for terminal in rows(path):
        pass
    if terminal is None:
        raise ValueError("missing world metrics")
    horizon = int(terminal["tick"])
    if terminal["status"] not in ("complete", "capacity_stop"):
        raise ValueError("requires a finished or capacity-stopped world")
    people, timeline = {}, []
    for row in rows(path.with_suffix(".pixels.csv")):
        ident, born, tick = (int(row[k]) for k in ("pixel_id", "birth_tick", "tick"))
        parents = [int(row[k]) for k in ("parent1", "parent2") if int(row[k])]
        if not 1 <= ident or not 0 <= born <= tick <= horizon or any(p >= ident for p in parents):
            raise ValueError("invalid identity chronology")
        if row["event"] not in ("birth", "death", "sample"):
            raise ValueError("unknown individual event")
        info = people.setdefault(ident, {"birth_tick": born, "parents": parents,
                                         "birth_record": False, "death": None, "latest": None})
        if info["birth_tick"] != born or info["parents"] != parents:
            raise ValueError("inconsistent individual identity")
        if info["death"] is not None:
            raise ValueError("record after death")
        if info["latest"] and tick < int(info["latest"]["tick"]):
            raise ValueError("out-of-order individual record")
        if row["event"] == "birth":
            if info["birth_record"] or tick != born or ident <= 2:
                raise ValueError("invalid birth record")
            info["birth_record"] = True
        if row["event"] == "death":
            if ident <= 2:
                raise ValueError("founder death")
            info["death"] = tick
        info["latest"] = row
        if ident == pixel:
            timeline.append(row)
    if (len(people) != int(terminal["births"])+2
            or sum(p["death"] is not None for p in people.values()) != int(terminal["deaths"])
            or sum(p["death"] is None for p in people.values()) != int(terminal["living"])
            or sorted(people) != list(range(1, len(people)+1))):
        raise ValueError("incomplete population evidence")
    for ident, info in people.items():
        if any(p not in people for p in info["parents"]):
            raise ValueError("missing parent identity")
        if info["death"] is None and int(info["latest"]["tick"]) != horizon:
            raise ValueError("missing final living sample")
        if ident > 2 and not info["birth_record"] and not (
            info["death"] == info["birth_tick"] and int(info["latest"]["death_cause"]) == 4
        ):
            raise ValueError("missing birth event")
    if pixel not in people:
        raise LookupError(f"Pixel #{pixel} not recorded in {path.stem}")
    target = people[pixel]
    children = sorted(i for i,p in people.items() if pixel in p["parents"])
    descendants = {pixel}
    # IDs increase with birth; parents precede children, so one pass suffices.
    for ident in sorted(people):
        if descendants.intersection(people[ident]["parents"]):
            descendants.add(ident)
    descendants.discard(pixel)
    contributions = {}
    for suffix, field, name in ((".events.csv", "pixel_id", "research_events"),
                                (".buildings.csv", "builder_id", "construction_events")):
        source = path.with_suffix(suffix)
        contributions[name] = ([row for row in rows(source) if int(row[field]) == pixel]
                               if source.exists() else None)
    last = target["latest"]
    end_tick = target["death"] if target["death"] is not None else horizon
    stats = {key: int(last[key]) if last.get(key) else None
             for key in ("STR", "DEX", "CON", "INT", "WIS", "CHA")}
    return {"schema": 1, "world": path.stem, "run": path.parent.name,
            "accepted_seed": int(terminal["accepted_seed"]), "as_of_tick": horizon,
            "pixel_id": pixel, "founder": pixel <= 2,
            "status": "deceased" if target["death"] is not None else "alive_at_last_tick",
            "birth_tick": target["birth_tick"], "death_tick": target["death"],
            "age_years": (end_tick-target["birth_tick"])/YEAR if pixel > 2 else None,
            "elapsed_founder_years": horizon/YEAR if pixel <= 2 else None,
            "parents": target["parents"], "children": children,
            "descendants": sorted(descendants), "last_observation": last,
            "attributes": stats if pixel > 2 else None,
            "recorded_contributions": contributions,
            "unavailable": ["names", "lifetime_work_totals", "relationships", "causal_legacy"],
            "timeline": timeline, "timeline_note": "Birth/death events and periodic samples; not every action."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("world_csv", type=Path)
    parser.add_argument("pixel_id", type=int)
    args = parser.parse_args()
    print(json.dumps(biography(args.world_csv, args.pixel_id), indent=2))


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        main()
    except (OSError, ValueError, KeyError, LookupError):
        LOG.exception("Pixel biography unavailable")
        raise SystemExit(1)
