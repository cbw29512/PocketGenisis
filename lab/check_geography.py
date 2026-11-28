"""Assert the matched-map experiment changes only initial founder locations."""
import csv
import logging
from pathlib import Path
import sys


def rows(folder, site, kind):
    with (folder / f"{site}.{kind}.csv").open(newline="") as stream:
        return list(csv.DictReader(stream))


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    folder = Path(sys.argv[1])
    natural = rows(folder, "natural", "land")
    grass = rows(folder, "grassland", "land")
    require(len(natural) == len(grass) == 6000, "map size mismatch")
    for a, b in zip(natural, grass):
        require({k: v for k, v in a.items() if k != "founder_spawn"} ==
                {k: v for k, v in b.items() if k != "founder_spawn"},
                "geography or resource stocks changed during intervention")
    starts = [r for r in grass if r["founder_spawn"] != "0"]
    require(len(starts) == 2 and all(r["biome"] == "1" for r in starts),
            "grassland treatment missing")
    a = [r for r in rows(folder, "natural", "pixels") if r["tick"] == "0"]
    b = [r for r in rows(folder, "grassland", "pixels") if r["tick"] == "0"]
    require(len(a) == len(b) == 2, "founder evidence missing")
    for x, y in zip(a, b):
        require({k: v for k, v in x.items() if k not in {"x", "y", "biome"}} ==
                {k: v for k, v in y.items() if k not in {"x", "y", "biome"}},
                "founder traits or other state changed during intervention")
    logging.info("PASS identical land/stocks and founder state; valid grassland start")


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        main()
    except (OSError, ValueError, RuntimeError, IndexError):
        logging.exception("Geography regression failed")
        raise SystemExit(1)
