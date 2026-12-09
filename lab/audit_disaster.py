"""Independent fictional disaster roll and archive reconciliation."""
import csv
from personality_replay import splitmix

DOMAIN = 0x4449534153544552
FIELDS = ["tick", "pixel_id", "x", "y", "protected", "roll",
          "health_before", "health_after"]


def draw(seed, year, actor):
    _, root = splitmix(seed ^ DOMAIN)
    _, event = splitmix(root ^ year)
    state, value = splitmix(event ^ actor)
    while value < (1 << 64) % 1000:
        state, value = splitmix(state)
    return value % 1000


def verify(rows, seed, events, eden, width, height):
    """Reconcile every emitted receipt with independent seeded draws."""
    fatal = set()
    last = (0, 0)
    count = 0
    for row in rows:
        tick, actor, x, y, protected, roll, before, after = (
            int(row[key]) for key in FIELDS)
        key = (tick, actor)
        if (tick not in events or actor < 3 or key <= last or
                not 0 <= x < width or not 0 <= y < height or
                protected not in (0, 1) or not 1 <= before <= 100):
            raise ValueError("Invalid disaster receipt identity")
        if (y*width+x == eden and not protected or
                roll != (1000 if protected else draw(seed, events[tick], actor)) or
                after != (0 if not protected and roll < 990 else before)):
            raise ValueError("Invalid disaster protection, die or consequence")
        if not after:
            fatal.add(key)
        count += 1
        last = key
    return count, fatal


def segment(path, prefix, seed, events, eden, width, height):
    with (path / f"{prefix}.disaster.csv").open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise ValueError("Invalid disaster evidence schema")
        count, fatal = verify(reader, seed, events, eden, width, height)
    actual = set()
    with (path / f"{prefix}.pixels.csv").open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            if row["event"] == "death" and row["death_cause"] == "11":
                key = (int(row["tick"]), int(row["pixel_id"]))
                if key in actual or row["health"] != "0":
                    raise ValueError("Invalid archived disaster fatality")
                actual.add(key)
    if actual != fatal:
        raise ValueError("Disaster rolls and archive fatalities disagree")
    return count, len(fatal)
