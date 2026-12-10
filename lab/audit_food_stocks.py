"""Reconcile independent site-owned food ledgers at committed boundaries."""
from collections import Counter
from itertools import groupby

from observatory_evidence import rows, uint
from audit_food_sites import MAX_TILE, MAX_U64, local

IDENTITY = ("building_local_id", "tile")
STOCK = ("stored_food", "food_deposited", "food_withdrawn", "food_spoiled",
         "care_withdrawals", "reserve_target", "reserve_refilling", "drying_pending",
         "dried_food", "drying_fuel", "drying_failed")
FIELDS = ("tick", "store_index", *IDENTITY, *STOCK)
COUNTERS = ("food_deposited", "food_withdrawn", "food_spoiled", "care_withdrawals",
            "dried_food", "drying_fuel", "drying_failed")
CAPACITY = 64


WITHDRAWAL_FIELDS = ("tick", "store_id", "recipient_id", "provider_id", "withdrawn_total",
                     "store_tile", "source_tile", "recipient_tile", "balance_before", "balance_after")


def withdrawal_rows(folder, prefix, start, end, sites, ration=False):
    previous = start
    recipients = set()
    fields = WITHDRAWAL_FIELDS + (("ration_expiry",) if ration else ())
    for row in rows(folder / f"{prefix}.food-withdrawals.csv", fields):
        tick, ident, recipient, provider, total, store, source, target, before, after = (
            uint(row[k], k, MAX_U64) for k in WITHDRAWAL_FIELDS)
        if tick != previous:
            recipients.clear()
        if (not start < tick <= end or tick < previous or not ident or not recipient or not provider or
                recipient in recipients or not total or not 0 <= after < before <= CAPACITY or
                before != after + 1 or max(store, source, target) > MAX_TILE or
                not local(store, source) or not local(source, target)):
            raise ValueError("Invalid actual reserve withdrawal receipt")
        expiry = uint(row.get("ration_expiry", "0"), "ration expiry", MAX_U64)
        if expiry and (recipient < 3 or recipient != provider or source != target or expiry <= tick):
            raise ValueError("Invalid reserve ration transfer")
        # Survival uses the store before advancing the clock; a store
        # completed in finalization at the effective tick is not eligible.
        sites.require(ident, "Food store", store, tick-1)
        recipients.add(recipient)
        previous = tick
        yield tick, ident, total, recipient != provider, bool(expiry)


class FoodStockAudit:
    """Bounded memory: one snapshot and one receipt counter per store."""
    def __init__(self, count, withdrawals=False, ration=False):
        if not 1 <= count <= 8:
            raise ValueError("Invalid declared food store count")
        self.count = count
        self.withdrawals = withdrawals
        self.ration = ration
        self.ration_total = 0
        self.gathered_food = 0
        self.previous = [dict.fromkeys((*IDENTITY, *STOCK), 0) for _ in range(count)]

    def boundary(self, folder, prefix, start, end, sites):
        receipt = iter(rows(folder / f"{prefix}.food-work.csv",
                            ("tick", "task", "reserve_building_id")))
        pending = next(receipt, None)
        fields = ("tick", *STOCK)
        if self.ration:
            fields += ("portable_community_ration_food", "portable_gathered_food")
        service = iter(rows(folder / f"{prefix}.services.csv", fields))
        withdrawn = iter(withdrawal_rows(folder, prefix, start, end, sites, self.ration)) if self.withdrawals else iter(())
        next_withdrawal = next(withdrawn, None)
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
            debits, assisted = Counter(), Counter()
            ration_count = 0
            prior = {s["building_local_id"]: s["food_withdrawn"] for s in self.previous
                     if s["building_local_id"]}
            while next_withdrawal is not None and next_withdrawal[0] <= tick:
                _, ident, total, care, ration = next_withdrawal
                ration_count += int(ration)
                debits[ident] += 1
                assisted[ident] += int(care)
                if total != prior.get(ident, 0) + debits[ident]:
                    raise ValueError("Food withdrawal cumulative identity mismatch")
                next_withdrawal = next(withdrawn, None)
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
                if self.withdrawals and (state["food_withdrawn"]-old["food_withdrawn"] != debits.pop(ident, 0) or
                        state["care_withdrawals"]-old["care_withdrawals"] != assisted.pop(ident, 0)):
                    raise ValueError("Actual reserve withdrawals disagree with stock boundaries")
                observed.append(state)
            expected = {identity for identity, (kind, _, finished) in sites.completed.items()
                        if kind == "Food store" and finished <= tick}
            if len(observed) != self.count or seen != expected or credited or dried or debits or assisted:
                raise ValueError("Incomplete physical food stock boundary")
            aggregate = {k: sum(s[k] for s in observed) for k in STOCK}
            aggregate["reserve_refilling"] = int(bool(aggregate["reserve_refilling"]))
            row = next(service, None)
            if row is None or uint(row["tick"], "service tick") != tick or any(
                    uint(row[k], k, MAX_U64) != aggregate[k] for k in STOCK):
                raise ValueError("Food store totals disagree with service snapshot")
            if self.ration:
                transferred = uint(row["portable_community_ration_food"], "ration credit", MAX_U64)
                gathered = uint(row["portable_gathered_food"], "portable food credit", MAX_U64)
                if (transferred != self.ration_total + ration_count or transferred > gathered
                        or gathered < self.gathered_food + ration_count
                        or (last is None and gathered != self.gathered_food)):
                    raise ValueError("Store ration debit disagrees with portable credit")
                self.ration_total, self.gathered_food = transferred, gathered
            self.previous = observed
            last = tick
        if last != end or pending is not None or next_withdrawal is not None or next(service, None) is not None:
            raise ValueError("Incomplete food stock segment")
