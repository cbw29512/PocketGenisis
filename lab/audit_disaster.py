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


def segment(path, prefix, seed, events, eden, width, height, year=None, start=0):
    with (path / f"{prefix}.disaster.csv").open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise ValueError("Invalid disaster evidence schema")
        receipts = list(reader)
        count, fatal = verify(receipts, seed, events, eden, width, height)
    # Reconcile the archive while streaming the same rows into the cohort
    # replay. No second full population-history scan on disaster segments.
    actual = set()
    def observed(rows):
        for row in rows:
            if row["event"] == "death" and row["death_cause"] == "11":
                key = (int(row["tick"]), int(row["pixel_id"]))
                if key in actual or row["health"] != "0":
                    raise ValueError("Invalid archived disaster fatality")
                actual.add(key)
            yield row

    with (path / f"{prefix}.pixels.csv").open(newline="", encoding="utf-8") as stream:
        rows = observed(csv.DictReader(stream))
        if year is not None and events:
            cohort(rows, receipts, events, eden, width, height, year, start)
        else:
            # Even without a scheduled event, reject unexplained archive deaths.
            for _ in rows:
                pass
    if actual != fatal:
        raise ValueError("Disaster rolls and archive fatalities disagree")
    return count, len(fatal)


def cohort(rows, receipts, events, eden, width, height, year, start):
    """Replay the living set at the post-ordinary-mortality, pre-delivery boundary.

    Use actual boundary samples and lifecycle rows, not a count from the
    disaster producer. Late accident/conflict and parental deaths happen
    after the disaster; newly born/reseeded identities do not yet exist.
    """
    from itertools import groupby
    live = {}
    early = {1, 2, 3, 5, 7}
    pending = iter(groupby(rows, key=lambda r: int(r["tick"])))
    group = next(pending, None)
    by_tick = {}
    for row in receipts:
        by_tick.setdefault(int(row["tick"]), []).append(row)
    # Merge scheduled event ticks with actual lifecycle ticks (including
    # events with no lifecycle rows); retain only the current live roster.
    def origin(row):
        return tuple(int(row[k]) for k in ("birth_tick", "initial_age_years", "parent1", "parent2"))
    previous = start
    due = iter(sorted(events))
    event = next(due, None)
    while group is not None or event is not None:
        tick = min(x for x in (group[0] if group else None, event) if x is not None)
        if tick < previous:
            raise ValueError("Nonchronological disaster census")
        batch = list(group[1]) if group is not None and group[0] == tick else []
        if group is not None and group[0] == tick:
            group = next(pending, None)
        deaths, arrivals, samples = {}, {}, {}
        # An arrival and a sample of the same actor are legal at one tick;
        # two records in the same lifecycle category are not.
        for row in batch:
            ident = int(row["pixel_id"])
            kind = row["event"]
            if kind == "death":
                target = deaths
            elif kind in ("birth", "creation"):
                target = arrivals
            elif kind == "sample" and ident >= 3:
                target = samples
            else:
                continue
            if ident in target:
                raise ValueError("Duplicate disaster census identity")
            target[ident] = row
        if tick == start:
            if event == tick:
                raise ValueError("Disaster on committed starting boundary")
            live = {ident: origin(row) for ident, row in samples.items()}
        else:
            if event == tick:
                expected = set(live) - {ident for ident, row in deaths.items()
                                        if int(row["death_cause"]) in early}
                actual = by_tick.pop(tick, [])
                if {int(row["pixel_id"]) for row in actual} != expected:
                    raise ValueError("Disaster exposed cohort incomplete or foreign")
                for row in actual:
                    ident = int(row["pixel_id"])
                    born, initial, parent1, parent2 = live[ident]
                    protected = (int(row["y"])*width+int(row["x"]) == eden or
                                 (parent1 == 1 and parent2 == 2 and initial+(tick-born)//year < 18))
                    if int(row["protected"]) != int(protected):
                        raise ValueError("Disaster protection differs from living identity")
                event = next(due, None)
            for ident in deaths:
                live.pop(ident, None)
            for ident, row in arrivals.items():
                if ident in live:
                    raise ValueError("Duplicate living identity")
                live[ident] = origin(row)
            if samples and set(samples) != set(live):
                raise ValueError("Disaster census differs from boundary sample")
        previous = tick
    if by_tick:
        raise ValueError("Unmatched disaster receipts")
