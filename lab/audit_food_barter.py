"""Independent replay of local reciprocal supply transactions."""
from observatory_evidence import rows, uint

FIELDS = ("barter_partner_id", "barter_partner_community", "barter_destination",
          "barter_food_before", "barter_food_after", "barter_water_before",
          "barter_water_after", "barter_units")
TOTALS = ("barter_exchanges", "barter_units", "barter_last_tick")
AUTHORITY = ("trade_source_polity", "trade_destination_polity", "trade_source_chair", "trade_destination_chair")
TRADE_TOTALS = ("trade_exchanges", "trade_units", "trade_last_tick", "trade_last_source",
                "trade_last_destination", "trade_last_source_chair", "trade_last_destination_chair")
SLOTS = ("trade_source_slot", "trade_destination_slot", "trade_field_index")
SLOT_TOTALS = ("trade_last_source_slot", "trade_last_destination_slot", "trade_last_field_index")
PAIRS = tuple((a, b) for a in range(1, 5) for b in range(a+1, 5))
PAIR_TOTALS = tuple(f"trade_pair_{i}_{k}" for i in range(len(PAIRS))
                    for k in ("first", "second", "exchanges", "units", "last_tick"))
PAIR_CHAIRS = tuple(f"trade_pair_{i}_{k}" for i in range(len(PAIRS))
                    for k in ("first_chair", "second_chair"))
MAX_U64 = (1 << 64) - 1


def indices(row):
    values = tuple(uint(row[k], k, 4) for k in SLOTS)
    a, b, field = values
    if any(values) and (not a or not b or a == b or not field):
        raise ValueError("Invalid trade slot indices")
    return values


def authority(row):
    present = [k in row for k in AUTHORITY]
    if not any(present):
        return (0, 0, 0, 0)
    if not all(present):
        raise ValueError("Incomplete bilateral trade authority")
    a, b, x, y = (uint(row[k], k, MAX_U64) for k in AUTHORITY)
    if any((a, b, x, y)) and (not a or not b or a == b or x < 3 or y < 3 or x == y):
        raise ValueError("Invalid bilateral trade authority")
    return a, b, x, y


def exchange(row, food_delta, water_delta, stage_delta):
    """Return conserved traded units, or zero for an ordinary farm task."""
    present = [key in row for key in FIELDS]
    if not any(present):
        return 0
    if not all(present):
        raise ValueError("Incomplete barter receipt")
    values = [uint(row[key], key, MAX_U64) for key in FIELDS]
    partner, community, destination, fb, fa, wb, wa, n = values
    treaty = authority(row)
    if not n:
        if any(values) or any(treaty):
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
            not source_community or not community or (source_community == community and not treaty[0]) or
            (treaty[0] and (treaty[3] != partner or treaty[2] == actor)) or
            not 1 <= n <= 4 or stage_delta or food_delta != -n or water_delta != n or
            not 0 <= fb < 80 or fa != fb+n or fa > 80 or
            not 24 < wb <= 65535 or wa != wb-n or wa < 24 or
            source_food-n < 24 or source_water+n > 12 or
            n != min(4, source_food-24, 80-fb, wb-24, 12-source_water)):
        raise ValueError("Unbalanced or ineligible barter")
    return n


def initial(version):
    return dict.fromkeys(TOTALS + (TRADE_TOTALS if version in ("2", "3", "4") else ()) +
                         (SLOT_TOTALS + PAIR_TOTALS if version in ("3", "4") else ()) +
                         (PAIR_CHAIRS if version == "4" else ()), 0)


def boundary(folder, prefix, start, end, previous, version="1"):
    """Reconcile each sampled boundary with the intervening work receipts."""
    negotiated = version in ("2", "3", "4")
    paired = version in ("3", "4")
    terms = version == "4"
    totals = (TOTALS + (TRADE_TOTALS if negotiated else ()) +
              (SLOT_TOTALS + PAIR_TOTALS if paired else ()) + (PAIR_CHAIRS if terms else ()))
    source = iter(rows(folder / f"{prefix}.farm-work.csv",
                       ("tick", "task", "actor_id", "community_id", "tile",
                        "food_before", "food_after", "water_before", "water_after",
                        "stage_before", "stage_after", *FIELDS, *(AUTHORITY if negotiated else ()),
                        *(SLOTS if paired else ()), *(("site_slot",) if paired else ()))))
    # The council stream records changes after the paid work phase. Use
    # the last committed authority strictly before each trade tick.
    councils = {}
    changes = iter(rows(folder / f"{prefix}.food-council.csv",
                        ("tick", "event", "council_slot", "store_id", "chair_id", "field_mask"))) if negotiated else iter(())
    change = next(changes, None)
    receipt = next(source, None)
    last = None
    state = dict(previous)
    for row in rows(folder / f"{prefix}.services.csv", ("tick", *totals)):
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
                if negotiated:
                    while change is not None and int(change["tick"]) < at:
                        councils[int(change["council_slot"])] = (
                            int(change["store_id"]), int(change["chair_id"]), int(change["field_mask"]))
                        change = next(changes, None)
                    a, b, x, y = authority(receipt)
                    slot_values = indices(receipt) if paired else (0, 0, 0)
                    if paired and bool(a) != bool(slot_values[0]):
                        raise ValueError("Trade authority lacks physical slot")
                    if a:
                        # IDs and chair terms must come from actual distinct
                        # institutions, not research-community labels.
                        if not any(s == a and c == x and m for s, c, m in councils.values()) or not any(
                                s == b and c == y and m for s, c, m in councils.values()):
                            raise ValueError("Trade lacks bilateral council authority")
                        if paired:
                            i, j, field = slot_values
                            source_term = councils.get(i-1, (0, 0, 0))
                            target_term = councils.get(j-1, (0, 0, 0))
                            # Unified catalog: primary field slot 3; the
                            # three expanded slots follow 6 kinds + 8 huts.
                            if (source_term[:2] != (a, x) or target_term[:2] != (b, y) or
                                    not source_term[2] & (1 << (field-1)) or
                                    int(receipt["site_slot"]) != (3 if field == 1 else 12+field)):
                                raise ValueError("Trade outside actual council field jurisdiction")
                            for k, v in zip(SLOT_TOTALS, slot_values):
                                state[k] = v
                            idx = PAIRS.index(tuple(sorted((i, j))))
                            key = f"trade_pair_{idx}_"
                            first, second = (a, b) if i < j else (b, a)
                            if state[key+"exchanges"] and (state[key+"first"], state[key+"second"]) != (first, second):
                                raise ValueError("Trade changed physical pair identity")
                            state[key+"first"], state[key+"second"] = first, second
                            state[key+"exchanges"] += 1
                            state[key+"units"] += n
                            state[key+"last_tick"] = at
                            if terms:
                                state[key+"first_chair"], state[key+"second_chair"] = (x, y) if i < j else (y, x)
                        state["trade_exchanges"] += 1
                        state["trade_units"] += n
                        state["trade_last_tick"] = at
                        for k, v in zip(TRADE_TOTALS[3:], (a, b, x, y)):
                            state[k] = v
            if paired and not n and any(indices(receipt)):
                raise ValueError("Uncommitted trade slot evidence")
            receipt = next(source, None)
        observed = {k: uint(row[k], k, MAX_U64) for k in totals}
        if observed != state:
            raise ValueError("Barter receipts do not reconcile to persisted totals")
        last = tick
    if last != end or receipt is not None:
        raise ValueError("Incomplete barter segment")
    return state
