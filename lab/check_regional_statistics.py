"""Reconcile monthly geographic aggregates with independent world totals."""
import csv
import logging
import sys
from collections import defaultdict
from pathlib import Path


def verify(path, region_path=None):
    with path.open(newline="") as stream:
        world = {int(row["tick"]): row for row in csv.DictReader(stream)}
    with (region_path or path.with_suffix(".regions.csv")).open(newline="") as stream:
        groups = defaultdict(list)
        for row in csv.DictReader(stream):
            groups[int(row["tick"])].append(row)
    if set(world) != set(groups):
        raise ValueError(f"{path}: missing or unexpected regional snapshot")
    for tick, rows in groups.items():
        if sorted(int(r["biome"]) for r in rows) != list(range(5)):
            raise ValueError(f"{path}: duplicate or missing biome at {tick}")
        def total(key):
            return sum(int(r[key]) for r in rows)
        expected = world[tick]
        if total("tiles") != 6000 or total("founders") != 2:
            raise ValueError(f"{path}: geography/founder mismatch at {tick}")
        if total("mortals") != int(expected["living"])-2:
            raise ValueError(f"{path}: population mismatch at {tick}")
        for key in ("food", "water", "infants", "children", "adolescents", "adults", "elders"):
            if total(key) != int(expected[key]):
                raise ValueError(f"{path}: {key} mismatch at {tick}")
        for row in rows:
            n = int(row["mortals"])
            if sum(int(row[k]) for k in ("infants", "children", "adolescents", "adults", "elders")) != n:
                raise ValueError(f"{path}: regional age mismatch at {tick}")
            if any(not 0 <= int(row[k]) <= 100*n for k in
                   ("mortal_health_sum", "mortal_hunger_sum", "mortal_thirst_sum", "mortal_fatigue_sum")):
                raise ValueError(f"{path}: regional need bounds at {tick}")
            minerals = ("clay", "copper", "tin", "iron", "coal", "gold", "silver", "gem")
            advanced = ("petroleum", "natural_gas", "uranium", "lithium", "rare_earths")
            if any(k in row for k in advanced):
                if not all(k in row for k in advanced):
                    raise ValueError(f"{path}: incomplete advanced endowment columns")
                minerals += advanced
            if sum(int(row[k]) for k in minerals) != int(row["ore_units"]):
                raise ValueError(f"{path}: mineral balance mismatch at {tick}")
    return len(groups)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        count = 0
        for folder in map(Path, sys.argv[1:]):
            for path in sorted(folder.glob("seed-*.csv")):
                if path.name.count(".") == 1:
                    count += verify(path)
        if not count:
            raise ValueError("no regional snapshots verified")
        logging.info("Verified %s regional snapshot groups", count)
    except (OSError, ValueError, KeyError):
        logging.exception("Regional statistics audit failed")
        raise SystemExit(1)
