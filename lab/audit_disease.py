"""Reconcile completed fictional disease event ledgers with mortality evidence."""
import argparse
import csv
import json
import logging
from collections import Counter
from pathlib import Path

LOG = logging.getLogger("disease-audit")
EVENTS = {"introduction", "transmission", "recovery", "fatal", "immunity_expired"}


def rows(path):
    with path.open(newline="") as stream:
        reader = csv.DictReader(stream)
        if not reader.fieldnames:
            raise ValueError(f"Missing header: {path}")
        for row in reader:
            if None in row or any(value is None for value in row.values()):
                raise ValueError(f"Malformed row: {path}")
            yield row


def audit(path):
    # Completed-run only: do not infer missing events from a live writer.
    last = None
    for last in rows(path):
        pass
    if last is None or last["status"] not in ("complete", "capacity_stop"):
        raise ValueError(f"Not a terminal experiment: {path}")
    horizon = int(last["tick"])
    deaths = {}
    births = {1: 0, 2: 0}
    for row in rows(path.with_suffix(".pixels.csv")):
        ident, born, tick = (int(row[k]) for k in ("pixel_id", "birth_tick", "tick"))
        if not 0 <= born <= tick <= horizon:
            raise ValueError("Invalid lifetime chronology")
        if births.setdefault(ident, born) != born:
            raise ValueError("Inconsistent birth tick")
        if row["event"] == "death":
            if ident in deaths:
                raise ValueError("Duplicate death")
            deaths[ident] = (tick, int(row["death_cause"]))
    expected = {ident: tick for ident, (tick, cause) in deaths.items() if cause == 5}
    if len(expected) != int(last["disease"]):
        raise ValueError("Disease mortality aggregate mismatch")
    active, protected, fatal = {}, set(), {}
    counts = Counter()
    previous = 0
    for row in rows(path.with_suffix(".disease.csv")):
        tick, ident, strain, immunity, contacts, health = (
            int(row[k]) for k in ("tick", "pixel_id", "strain", "immunity_pulses",
                                  "infectious_contacts", "health"))
        kind = row["event"]
        if (not previous <= tick <= horizon or tick % 60 or tick == 0
                or ident not in births or tick < births[ident]
                or (ident in deaths and tick > deaths[ident][0])
                or strain not in (0, 1) or kind not in EVENTS
                or not 0 <= health <= 100 or min(immunity, contacts) < 0):
            raise ValueError(f"Invalid disease event: {row}")
        previous = tick
        key = (ident, strain)
        if ident in fatal:
            raise ValueError("Event after fatal disease injury")
        if kind in ("introduction", "transmission"):
            if key in active or key in protected or not health or immunity:
                raise ValueError("Invalid infection transition")
            if (kind == "transmission") != (contacts > 0):
                raise ValueError("Invalid transmission evidence")
            active[key] = tick
        elif kind in ("recovery", "fatal"):
            if key not in active or tick <= active.pop(key) or contacts:
                raise ValueError("Outcome without an earlier infection")
            if kind == "fatal":
                if health or immunity or ident <= 2:
                    raise ValueError("Invalid fatal disease injury")
                fatal[ident] = tick
            else:
                if not health:
                    raise ValueError("Recovery without living patient")
                if immunity:
                    protected.add(key)
        elif kind == "immunity_expired":
            if key not in protected or immunity or contacts or not health:
                raise ValueError("Invalid immunity expiration")
            protected.remove(key)
        counts[kind] += 1
    if fatal != expected:
        raise ValueError("Disease fatal events do not reconcile with death ledger")
    censored_dead = sum(ident in deaths for ident, _ in active)
    censored_living = len(active) - censored_dead
    return {"file": path.name, "horizon_tick": horizon,
            "events": dict(sorted(counts.items())),
            "fatal_mortals": len(fatal),
            "unresolved_episodes_at_death": censored_dead,
            "ongoing_episodes_at_horizon": censored_living}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", nargs="+", type=Path)
    args = parser.parse_args()
    try:
        count = 0
        for folder in args.folders:
            for path in sorted(folder.glob("seed-*.csv")):
                if path.name.count(".") == 1:
                    print(json.dumps(audit(path)))
                    count += 1
        if not count:
            raise ValueError("No terminal world metrics")
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Disease evidence audit failed")
        return 1
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
