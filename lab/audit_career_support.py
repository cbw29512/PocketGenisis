"""Reconcile retirement support events with actual store and workplace receipts."""
from itertools import groupby
from heapq import merge
from observatory_evidence import rows, uint
from audit_food_sites import FoodSites

FIELDS = ("tick", "pixel_id", "support_site", "retired_since", "role_id",
          "balance", "target", "water", "chance_bps", "event")


class SupportEvidence:
    def __init__(self, independent=False):
        self.sites = FoodSites()
        self.independent = independent
        self.positions = {}

    def segment(self, folder, prefix, start, end):
        self.sites.segment(folder, prefix, start, end)

        def positions():
            previous = start
            for row in rows(folder / f"{prefix}.career-positions.csv",
                            ("tick", "pixel_id", "role_id", "event", "building_local_id")):
                if row["event"] == "reviewed":
                    continue
                tick = uint(row["tick"], "tick")
                if not start < tick <= end or tick < previous:
                    raise ValueError("Nonchronological retirement positions")
                previous = tick
                yield tick, 0, (uint(row["pixel_id"], "actor"), uint(row["role_id"], "role"),
                                uint(row["building_local_id"], "building"), row["event"])

        def supports():
            previous = start
            for row in rows(folder / f"{prefix}.career-support.csv", FIELDS):
                tick, actor, site, since, role, balance, target, water, chance = (
                    uint(row[k], k) for k in FIELDS[:-1])
                kind = row["event"]
                if (not start < tick <= end or tick < previous or actor < 3 or
                        not 0 < site < since <= tick or kind not in (("retired", "reentry", "retired-independent") if self.independent else ("retired", "reentry"))):
                    raise ValueError("Invalid support receipt identity")
                previous = tick
                building = self.sites.completed.get(site)
                if not building or building[0] != "Food store" or building[2] > since:
                    raise ValueError("Retirement support has no completed physical store")
                if kind != "reentry":
                    roles = (4, 5, 6, 7, 8, 9, 10) if kind == "retired-independent" else (4, 6, 7)
                    if (since != tick or role not in roles or
                            not 0 < target <= balance <= 64 or not 0 < water <= 65535 or
                            not 0 < chance <= 10000):
                        raise ValueError("Retirement without real resource support")
                elif any((role, balance, target, water, chance)):
                    raise ValueError("Re-entry cannot claim support or paid labor")
                yield tick, 1, (actor, site, since, role, kind)

        for tick, group in groupby(merge(positions(), supports(), key=lambda x: (x[0], x[1])),
                                  key=lambda x: x[0]):
            departures, admitted = set(), set()
            # Replay actual responsibility transitions before retirement
            # receipts. Keep incumbents seen during this tick for a release
            # followed by succession on the same physical store.
            incumbents = set(self.positions.items())
            pending = []
            for _, kind, record in group:
                if kind:
                    pending.append(record)
                    continue
                actor, role, building, event = record
                if event == "appointed":
                    if building in self.positions:
                        raise ValueError("Duplicate support workplace incumbent")
                    self.positions[building] = (actor, role)
                    incumbents.add((building, (actor, role)))
                else:
                    if self.positions.pop(building, None) != (actor, role):
                        raise ValueError("Support workplace release mismatch")
                    if event == "retired":
                        if (actor, role) in departures:
                            raise ValueError("Duplicate retirement departure")
                        departures.add((actor, role))
            for actor, site, since, role, event in pending:
                if event != "reentry":
                    if self.independent and not any(building == site and holder != actor and job == 7
                                                   for building, (holder, job) in incumbents):
                        raise ValueError("Retirement support lacks actual storekeeper")
                    if event == "retired-independent":
                        if any(holder == actor for holder, _ in self.positions.values()):
                            raise ValueError("Independent retirement abandons occupied workplace")
                    else:
                        if (actor, role) in admitted:
                            raise ValueError("Duplicate supported retirement")
                        admitted.add((actor, role))
                yield tick, 7, (actor, site, since, role, event == "reentry")
            if departures != admitted:
                raise ValueError("Retirement support and workplace release disagree")
