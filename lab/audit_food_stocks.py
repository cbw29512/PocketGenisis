"""Reconcile independent site-owned food ledgers at committed boundaries."""
from collections import Counter
from itertools import groupby

from observatory_evidence import rows, uint
from audit_food_sites import MAX_TILE, MAX_U64

IDENTITY = ("building_local_id", "tile")
STOCK = ("stored_food", "food_deposited", "food_withdrawn", "food_spoiled",
         "care_withdrawals", "reserve_target", "reserve_refilling", "drying_pending",
         "dried_food", "drying_fuel", "drying_failed")
FIELDS = ("tick", "store_index", *IDENTITY, *STOCK)
COUNTERS = ("food_deposited", "food_withdrawn", "food_spoiled", "care_withdrawals",
            "dried_food", "drying_fuel", "drying_failed")
CAPACITY = 64


class FoodStockAudit:
    """Bounded memory: one snapshot and one receipt counter per store."""
    def __init__(self, count):
        if not 1 <= count <= 8:
            raise ValueError("Invalid declared food store count")
        self.count = count
        self.previous = [dict.fromkeys((*IDENTITY, *STOCK), 0) for _ in range(count)]

    def boundary(self, folder, prefix, start, end, sites):
        receipt = iter(rows(folder / f"{prefix}.food-work.csv",
                            ("tick", "task", "reserve_building_id")))
        pending = next(receipt, None)
        service = iter(rows(folder / f"{prefix}.services.csv", ("tick", *STOCK)))
        last = None
        for tick_text, group in groupby(
                rows(folder / f"{prefix}.food-stocks.csv", FIELDS), lambda r: r["tick"]):
            tick = uint(tick_text, "food stock tick")
            if not start <= tick <= end or (last is None and tick != start) or (
                    last is not None and tick <= last):
                raise ValueError("Invalid food stock boundary chronology")
            credited, dried = Counter(), Counter()
            while pending is not None and int(pending["tick"]) <= tick:
                at = uint(pending["tick"], "food work tick")
                if not start < at <= end:
                    raise ValueError("Food work outside stock segment")
                if pending["task"] != "cook":
                    identity = uint(pending["reserve_building_id"], "store ID", MAX_U64)
                    credited[identity] += 1
                    dried[identity] += int(pending["task"] == "start_drying")
                pending = next(receipt, None)
            observed = []
            seen = set()
            for row in group:
                index = uint(row["store_index"], "store index", self.count-1)
                if index != len(observed):
                    raise ValueError("Missing or duplicate food store slot")
                state = {k: uint(row[k], k, MAX_U64) for k in (*IDENTITY, *STOCK)}
                old = self.previous[index]
                ident = state["building_local_id"]
                if ident:
                    sites.require(ident, "Food store", state["tile"], tick)
                    if ident in seen or state["tile"] > MAX_TILE:
                        raise ValueError("Repeated physical store identity")
                    seen.add(ident)
                elif any(state.values()):
                    raise ValueError("Unfinished store owns food inventory")
                if (old["building_local_id"] and
                        any(state[k] != old[k] for k in IDENTITY)):
                    raise ValueError("Food store identity changed")
                if (state["stored_food"] + state["drying_pending"] > CAPACITY or
                        state["reserve_target"] > CAPACITY or state["reserve_refilling"] > 1 or
                        state["drying_pending"] > 1 or
                        state["reserve_refilling"] and state["stored_food"] >= state["reserve_target"] or
                        state["care_withdrawals"] > state["food_withdrawn"] or
                        state["food_deposited"] != sum(state[k] for k in (
                            "stored_food", "drying_pending", "food_withdrawn", "food_spoiled")) or
                        state["drying_fuel"] != sum(state[k] for k in (
                            "drying_pending", "dried_food", "drying_failed"))):
                    raise ValueError("Invalid conserved food store inventory")
                if last is None:
                    if state != old:
                        raise ValueError("Discontinuous food store boundary")
                elif (any(state[k] < old[k] for k in COUNTERS) or
                      state["food_deposited"] - old["food_deposited"] != credited.pop(ident, 0) or
                      state["drying_fuel"] - old["drying_fuel"] != dried.pop(ident, 0)):
                    raise ValueError("Food receipts credited to wrong store")
                observed.append(state)
            expected = {identity for identity, (kind, _, finished) in sites.completed.items()
                        if kind == "Food store" and finished <= tick}
            if len(observed) != self.count or seen != expected or credited or dried:
                raise ValueError("Incomplete physical food stock boundary")
            aggregate = {k: sum(s[k] for s in observed) for k in STOCK}
            aggregate["reserve_refilling"] = int(bool(aggregate["reserve_refilling"]))
            row = next(service, None)
            if row is None or uint(row["tick"], "service tick") != tick or any(
                    uint(row[k], k, MAX_U64) != aggregate[k] for k in STOCK):
                raise ValueError("Food store totals disagree with service snapshot")
            self.previous = observed
            last = tick
        if last != end or pending is not None or next(service, None) is not None:
            raise ValueError("Incomplete food stock segment")
