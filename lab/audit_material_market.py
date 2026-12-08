"""Verify the physical store and authoritative storekeeper for market garment issues."""
from itertools import groupby
from heapq import merge
from observatory_evidence import rows, uint
from audit_food_sites import FoodSites
from audit_career_positions import RELEASES


class MaterialMarket:
    def __init__(self):
        self.sites = FoodSites()
        self.managers = {}

    def segment(self, folder, prefix, start, end):
        self.sites.segment(folder, prefix, start, end)

        def positions():
            for row in rows(folder / f"{prefix}.career-positions.csv",
                            ("tick", "pixel_id", "building_local_id", "role_id", "event")):
                if uint(row["role_id"], "role") != 7 or row["event"] == "reviewed":
                    continue
                yield uint(row["tick"], "tick"), 0, row

        def issues():
            for row in rows(folder / f"{prefix}.clothing-work.csv",
                            ("tick", "actor_id", "tile", "market_building_id")):
                if uint(row["market_building_id"], "market"):
                    yield uint(row["tick"], "tick"), 1, row

        previous = start
        for tick, group in groupby(merge(positions(), issues(), key=lambda x: (x[0], x[1])),
                                  key=lambda x: x[0]):
            if not start < tick <= end or tick < previous:
                raise ValueError("Market evidence outside segment")
            previous = tick
            # Paid assembly may precede a late same-tick death release.
            # Keep each actual incumbent encountered at this tick only.
            eligible = set(self.managers.items())
            pending = []
            for _, kind, row in group:
                if kind:
                    pending.append(row)
                    continue
                building = uint(row["building_local_id"], "building")
                actor = uint(row["pixel_id"], "manager")
                if row["event"] == "appointed":
                    if building in self.managers:
                        raise ValueError("Duplicate market incumbent")
                    self.managers[building] = actor
                    eligible.add((building, actor))
                elif row["event"] in RELEASES:
                    if self.managers.pop(building, None) != actor:
                        raise ValueError("Market manager release mismatch")
                else:
                    raise ValueError("Unexpected market position transition")
            for row in pending:
                building = uint(row["market_building_id"], "market")
                actor = uint(row["actor_id"], "maker")
                tile = uint(row["tile"], "tile", 5999)
                self.sites.require(building, "Food store", tile, tick)
                if (building, actor) not in eligible:
                    raise ValueError("Market issue has no actual storekeeper")
