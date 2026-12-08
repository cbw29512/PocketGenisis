"""Reconcile retirement support events with actual store and workplace receipts."""
from itertools import groupby
from heapq import merge
from observatory_evidence import rows, uint
from audit_food_sites import FoodSites

FIELDS = ("tick", "pixel_id", "support_site", "retired_since", "role_id",
          "balance", "target", "water", "chance_bps", "event")


class SupportEvidence:
    def __init__(self):
        self.sites = FoodSites()

    def segment(self, folder, prefix, start, end):
        self.sites.segment(folder, prefix, start, end)

        def positions():
            previous = start
            for row in rows(folder / f"{prefix}.career-positions.csv",
                            ("tick", "pixel_id", "role_id", "event")):
                if row["event"] == "retired":
                    tick = uint(row["tick"], "tick")
                    if tick < previous:
                        raise ValueError("Nonchronological retirement positions")
                    previous = tick
                    yield tick, 0, (uint(row["pixel_id"], "actor"), uint(row["role_id"], "role"))

        def supports():
            previous = start
            for row in rows(folder / f"{prefix}.career-support.csv", FIELDS):
                tick, actor, site, since, role, balance, target, water, chance = (
                    uint(row[k], k) for k in FIELDS[:-1])
                kind = row["event"]
                if (not start < tick <= end or tick < previous or actor < 3 or
                        not 0 < site < since <= tick or kind not in ("retired", "reentry")):
                    raise ValueError("Invalid support receipt identity")
                previous = tick
                building = self.sites.completed.get(site)
                if not building or building[0] != "Food store" or building[2] > since:
                    raise ValueError("Retirement support has no completed physical store")
                if kind == "retired":
                    if (since != tick or role not in (4, 6, 7) or
                            not 0 < target <= balance <= 64 or not 0 < water <= 65535 or
                            not 0 < chance <= 10000):
                        raise ValueError("Retirement without real resource support")
                elif any((role, balance, target, water, chance)):
                    raise ValueError("Re-entry cannot claim support or paid labor")
                yield tick, 1, (actor, site, since, role, kind == "reentry")

        for tick, group in groupby(merge(positions(), supports(), key=lambda x: (x[0], x[1])),
                                  key=lambda x: x[0]):
            departures, admitted = set(), set()
            for _, kind, record in group:
                if not kind:
                    if record in departures:
                        raise ValueError("Duplicate retirement departure")
                    departures.add(record)
                else:
                    actor, _, _, role, reentry = record
                    if not reentry:
                        if (actor, role) in admitted:
                            raise ValueError("Duplicate supported retirement")
                        admitted.add((actor, role))
                    yield tick, 7, record
            if departures != admitted:
                raise ValueError("Retirement support and workplace release disagree")
