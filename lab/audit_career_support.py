"""Reconcile retirement support events with actual store and workplace receipts."""
from itertools import groupby
from heapq import merge
from observatory_evidence import rows, uint
from audit_food_sites import FoodSites
from audit_food_stocks import withdrawal_rows

FIELDS = ("tick", "pixel_id", "support_site", "retired_since", "role_id",
          "balance", "target", "water", "chance_bps", "event")


class SupportEvidence:
    def __init__(self, independent=False, sustained=False, withdrawals=False, windows=False, prospector=False, teacher=False, water_finder=False, waste_handler=False, forager=False, animal_tracker=False, hunter=False, seasonal_observer=False, route_scout=False, carrier=False):
        self.sites = FoodSites()
        self.independent = independent
        self.sustained = sustained
        self.tenures = {}
        self.withdrawals = withdrawals
        self.withdrawn = {}
        self.windows = windows
        self.prospector = prospector
        self.teacher = teacher
        self.water_finder = water_finder
        self.waste_handler = waste_handler
        self.forager = forager
        self.animal_tracker = animal_tracker
        self.hunter = hunter
        self.seasonal_observer = seasonal_observer
        self.route_scout = route_scout
        self.carrier = carrier
        self.active_windows = {}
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
            fields = FIELDS + (("window_since", "withdrawn_start", "withdrawn_now", "storekeeper_id") if self.sustained else ())
            for row in rows(folder / f"{prefix}.career-support.csv", fields):
                tick, actor, site, since, role, balance, target, water, chance = (
                    uint(row[k], k) for k in FIELDS[:-1])
                kind = row["event"]
                if self.windows and kind in ("window-open", "window-close"):
                    window = tuple(uint(row[k], k, (1 << 64)-1) for k in fields[len(FIELDS):])
                    began, old, new, manager = window
                    if (not start < tick <= end or tick < previous or actor != manager or manager < 3 or
                            not 0 < site <= began <= tick or since or role or water or chance or new < old or
                            (kind == "window-open" and (began != tick or old != new or not 0 < balance <= 64 or not 0 < target <= 64)) or
                            (kind == "window-close" and (balance or target))):
                        raise ValueError("Invalid support-window evidence")
                    building = self.sites.completed.get(site)
                    if not building or building[0] != "Food store" or building[2] > began:
                        raise ValueError("Support window lacks physical store")
                    previous = tick
                    yield tick, 1, (actor, site, since, role, kind, window)
                    continue
                if (not start < tick <= end or tick < previous or actor < 3 or
                        not 0 < site < since <= tick or kind not in (("retired", "reentry", "retired-independent") if self.independent else ("retired", "reentry"))):
                    raise ValueError("Invalid support receipt identity")
                previous = tick
                building = self.sites.completed.get(site)
                if not building or building[0] != "Food store" or building[2] > since:
                    raise ValueError("Retirement support has no completed physical store")
                if kind != "reentry":
                    roles = (*range(1,12 if self.prospector else 11), *((13,) if self.teacher else ()), *((14,) if self.water_finder else ()), *((15,) if self.waste_handler else ()), *((16,) if self.forager else ()), *((17,) if self.animal_tracker else ()), *((18,) if self.hunter else ()), *((19,) if self.seasonal_observer else ()), *((20,) if self.route_scout else ()), *((21,) if self.carrier else ())) if kind == "retired-independent" else (4, 6, 7)
                    if (since != tick or role not in roles or
                            not 0 < target <= balance <= 64 or not 0 < water <= 65535 or
                            not 0 < chance <= 10000):
                        raise ValueError("Retirement without real resource support")
                elif any((role, balance, target, water, chance)):
                    raise ValueError("Re-entry cannot claim support or paid labor")
                window = tuple(uint(row[k], k, (1 << 64)-1) for k in fields[len(FIELDS):])
                if self.sustained:
                    began, old, new, manager = window
                    if kind == "reentry":
                        if any(window):
                            raise ValueError("Re-entry cannot assert a support interval")
                    elif (not building[2] <= began <= tick or tick-began < 60 or
                          new <= old or manager < 3 or manager == actor or chance >= 10000):
                        raise ValueError("Unsupported retirement service interval")
                yield tick, 1, (actor, site, since, role, kind, window)

        def debits():
            for tick, site, total, _ in withdrawal_rows(folder, prefix, start, end, self.sites):
                yield tick, -1, (site, total)

        sources = (positions(), supports(), debits()) if self.withdrawals else (positions(), supports())
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])),
                                  key=lambda x: x[0]):
            departures, admitted = set(), set()
            # Replay actual responsibility transitions before retirement
            # receipts. Keep incumbents seen during this tick for a release
            # followed by succession on the same physical store.
            incumbents = set(self.positions.items())
            tenures = dict(self.tenures)
            pending = []
            for _, kind, record in group:
                if kind == -1:
                    site, total = record
                    if total != self.withdrawn.get(site, 0)+1:
                        raise ValueError("Missing or duplicate actual reserve meal")
                    self.withdrawn[site] = total
                    continue
                if kind:
                    pending.append(record)
                    continue
                actor, role, building, event = record
                if event == "appointed":
                    if building in self.positions:
                        raise ValueError("Duplicate support workplace incumbent")
                    self.positions[building] = (actor, role)
                    incumbents.add((building, (actor, role)))
                    self.tenures[building] = (actor, tick)
                    tenures.setdefault(building, (actor, tick))
                else:
                    if self.positions.pop(building, None) != (actor, role):
                        raise ValueError("Support workplace release mismatch")
                    self.tenures.pop(building, None)
                    if event == "retired":
                        if (actor, role) in departures:
                            raise ValueError("Duplicate retirement departure")
                        departures.add((actor, role))
            for actor, site, since, role, event, window in pending:
                if event in ("window-open", "window-close"):
                    began, old, new, manager = window
                    if self.withdrawn.get(site, 0) != new:
                        raise ValueError("Support window counter disagrees with actual meal debits")
                    identity = (began, old, manager)
                    if event == "window-open":
                        if site in self.active_windows or (site, (manager, 7)) not in incumbents:
                            raise ValueError("Support window without real staffed reserve")
                        self.active_windows[site] = identity
                    elif self.active_windows.pop(site, None) != identity:
                        raise ValueError("Support window closure mismatch")
                    continue
                if event != "reentry":
                    if self.independent and not any(building == site and holder != actor and job == 7
                                                   for building, (holder, job) in incumbents):
                        raise ValueError("Retirement support lacks actual storekeeper")
                    if self.sustained:
                        began, old, new, manager = window
                        if self.withdrawals and (self.withdrawn.get(site, 0) != new or old >= new):
                            raise ValueError("Retirement support does not match actual reserve meal ledger")
                        if self.windows and self.active_windows.get(site) != (began, old, manager):
                            raise ValueError("Retirement claims unobserved support window")
                        tenure = tenures.get(site)
                        if not tenure or tenure[0] != manager or tenure[1] > began:
                            raise ValueError("Support interval precedes actual storekeeper tenure")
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
