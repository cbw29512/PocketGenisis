"""Independent replay of local reciprocal supply transactions."""
from observatory_evidence import rows, uint

FIELDS = ("barter_partner_id", "barter_partner_community", "barter_destination",
          "barter_food_before", "barter_food_after", "barter_water_before",
          "barter_water_after", "barter_units")
TOTALS = ("barter_exchanges", "barter_units", "barter_last_tick")
MAX_U64 = (1 << 64) - 1


def exchange(row, food_delta, water_delta, stage_delta):
    """Return conserved traded units, or zero for an ordinary farm task."""
    present = [key in row for key in FIELDS]
    if not any(present):
        return 0
    if not all(present):
        raise ValueError("Incomplete barter receipt")
    values = [uint(row[key], key, MAX_U64) for key in FIELDS]
    partner, community, destination, fb, fa, wb, wa, n = values
    if not n:
        if any(values):
            raise ValueError("Nonempty zero-unit barter")
        return 0
    actor = uint(row["actor_id"], "actor", MAX_U64)
    source_community = uint(row["community_id"], "community", MAX_U64)
    source = uint(row["tile"], "source", 5999)
    if destination >= 6000 or abs(source % 100-destination % 100) + abs(source // 100-destination // 100) != 1:
        raise ValueError("Nonlocal barter")
    source_food = uint(row["food_before"], "source food", 65535)
    source_water = uint(row["water_before"], "source water", 65535)
    if (row["task"] != "distribute" or actor < 3 or partner < 3 or actor == partner or
            not source_community or not community or source_community == community or
            not 1 <= n <= 4 or stage_delta or food_delta != -n or water_delta != n or
            not 0 <= fb < 80 or fa != fb+n or fa > 80 or
            not 24 < wb <= 65535 or wa != wb-n or wa < 24 or
            source_food-n < 24 or source_water+n > 12 or
            n != min(4, source_food-24, 80-fb, wb-24, 12-source_water)):
        raise ValueError("Unbalanced or ineligible barter")
    return n


def boundary(folder, prefix, start, end, previous):
    """Reconcile each sampled boundary with the intervening work receipts."""
    source = iter(rows(folder / f"{prefix}.farm-work.csv",
                       ("tick", "task", "actor_id", "community_id", "tile",
                        "food_before", "food_after", "water_before", "water_after",
                        "stage_before", "stage_after", *FIELDS)))
    receipt = next(source, None)
    last = None
    state = dict(previous)
    for row in rows(folder / f"{prefix}.services.csv", ("tick", *TOTALS)):
        tick = uint(row["tick"], "service tick", MAX_U64)
        if not start <= tick <= end or (last is None and tick != start) or (last is not None and tick <= last):
            raise ValueError("Invalid barter snapshot chronology")
        while receipt is not None and int(receipt["tick"]) <= tick:
            at = int(receipt["tick"])
            if not start < at <= end:
                raise ValueError("Barter work outside committed segment")
            delta = lambda k: int(receipt[k+"_after"])-int(receipt[k+"_before"])
            n = exchange(receipt, delta("food"), delta("water"), delta("stage"))
            if n:
                if at <= state["barter_last_tick"]:
                    raise ValueError("Duplicate barter action")
                state["barter_exchanges"] += 1
                state["barter_units"] += n
                state["barter_last_tick"] = at
            receipt = next(source, None)
        observed = {k: uint(row[k], k, MAX_U64) for k in TOTALS}
        if observed != state:
            raise ValueError("Barter receipts do not reconcile to persisted totals")
        last = tick
    if last != end or receipt is not None:
        raise ValueError("Incomplete barter segment")
    return state
