"""Replay concurrent construction work and tool use against physical sites."""
from collections import Counter
from itertools import groupby
from heapq import merge

from observatory_evidence import rows, uint

U64 = (1 << 64) - 1
EVENT = ("tick", "event_kind", "building_local_id", "tile", "builder_id",
         "work", "required_work")
WORK = ("tick", "actor_id", "community_id", "tile", "technology", "retained_level",
        "knowledge", "work_before", "work_after", "stone_before", "stone_after",
        "durability_before", "durability_after", "mechanic")
SAMPLE = ("tick", "building_local_id", "tile", "work", "required_work", "stage",
          "builder_id", "last_work_tick", "tool_remaining", "tool_crafted", "tool_assisted")


class ConstructionToolAudit:
    """One record per physical construction site, no lifetime work history."""
    def __init__(self):
        self.sites = {}
        self.ids = set()
        self.totals = Counter()

    def work(self, row, tick, actors, tiles):
        actor = uint(row["actor_id"], "builder", U64)
        tile = uint(row["tile"], "tile", 5999)
        level = uint(row["retained_level"], "retained", 5)
        knows = uint(row["knowledge"], "knowledge", 1)
        community = uint(row["community_id"], "community", U64)
        site = self.sites.get(tile)
        if (not site or site["stage"] != "building" or site["builder"] != actor or
                actor < 3 or actor in actors or tile in tiles or (level and not community) or
                tick <= site["last"] or row["technology"] != "stone_tools" or
                row["mechanic"] != "deterministic_transaction"):
            raise ValueError("Invalid concurrent construction tool attribution")
        actors.add(actor)
        tiles.add(tile)
        before, after, stone, new_stone, durability, new_durability = (
            uint(row[k], k, 65535) for k in WORK[7:13])
        if before != site["work"] or durability != site["remaining"] or before >= site["required"]:
            raise ValueError("Discontinuous construction tool stock")
        # Reproduce only the existing deterministic transaction contract.
        remaining = site["required"] - before
        delta, debit, expected = 1, 0, durability
        if knows and before % 5 == 3 and remaining >= 2:
            if durability:
                delta, expected = 2, durability-1
                site["assisted"] += 1
            elif stone and remaining >= 7 and site["crafted"] < U64//8:
                delta, debit, expected = 0, 1, 8
                site["crafted"] += 1
        if (after != before+delta or new_stone != stone-debit or
                new_durability != expected or after > site["required"]):
            raise ValueError("Invalid construction tool benefit or cost")
        site.update(work=after, remaining=expected, last=tick)
        self.totals.update(actions=1, work=delta, stone=debit, assisted=int(delta==2),
                           manual_actions_replaced=int(delta == 2), tool_setup_actions=debit,
                           net_labor_saved=delta - 1)
        site["actions"] += 1

    def event(self, row, tick):
        action = row["event_kind"]
        if action == "repaired":
            return  # Existing building lifecycle audit owns repairs.
        ident = uint(row["building_local_id"], "building identity", U64)
        tile = uint(row["tile"], "tile", 5999)
        builder = uint(row["builder_id"], "builder", U64) if row["builder_id"] else 0
        work = uint(row["work"], "work")
        required = uint(row["required_work"], "required")
        site = self.sites.get(tile)
        if action == "started":
            if site or ident in self.ids or ident != tick or not required or work or builder < 3:
                raise ValueError("Invalid construction tool origin")
            self.ids.add(ident)
            self.sites[tile] = dict(identity=ident, required=required, builder=builder,
                                    stage="building", work=0, remaining=0, crafted=0,
                                    assisted=0, actions=0, last=tick)
            return
        if not site or ident != site["identity"] or required != site["required"] or work != site["work"]:
            raise ValueError("Construction lifecycle lacks matching work receipts")
        if action == "resumed" and site["stage"] == "abandoned" and builder >= 3:
            site.update(stage="building", builder=builder, last=tick)
        elif action == "completed" and site["stage"] == "building" and (
                builder == site["builder"] and work == required and site["last"] == tick):
            site.update(stage="complete", builder=0)
        elif action == "abandoned" and site["stage"] == "building" and work < required and (
                not builder or builder == site["builder"]):
            site.update(stage="abandoned", builder=0)
        else:
            raise ValueError("Invalid construction tool lifecycle")

    def snapshot(self, row, seen):
        tile = uint(row["tile"], "tile", 5999)
        site = self.sites.get(tile)
        if not site or tile in seen:
            raise ValueError("Missing or duplicate construction tool site")
        seen.add(tile)
        observed = {
            "identity": uint(row["building_local_id"], "building ID", U64),
            "required": uint(row["required_work"], "required"),
            "work": uint(row["work"], "work"),
            "remaining": uint(row["tool_remaining"], "durability", 8),
            "crafted": uint(row["tool_crafted"], "crafted", U64),
            "assisted": uint(row["tool_assisted"], "assisted", U64),
            "last": uint(row["last_work_tick"], "last work", U64),
            "stage": row["stage"],
            "builder": uint(row["builder_id"], "builder", U64) if row["builder_id"] else 0,
        }
        # Independent net labor reconciliation: one manual action per
        # progress unit; each assisted action replaces one manual action,
        # and every crafted tool adds one actual setup action.
        if (observed["assisted"] * 2 > observed["work"] or
                site["actions"] != observed["work"] - observed["assisted"] + observed["crafted"] or
                observed != {key: value for key, value in site.items() if key != "actions"} or
                observed["crafted"]*8-observed["assisted"] != observed["remaining"]):
            raise ValueError("Construction receipts do not reconcile to physical tool snapshot")

    def segment(self, folder, prefix, start, end):
        def stream(name, fields, order):
            for row in rows(folder / f"{prefix}.{name}.csv", fields):
                yield uint(row["tick"], "construction tick"), order, row
        sources = (stream("technology-tool-work", WORK, 0),
                   stream("buildings", EVENT, 1),
                   stream("building-samples", SAMPLE, 2),
                   stream("building-counts", ("tick", "site_count"), 3))
        first = last = None
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])), key=lambda x: x[0]):
            if not start <= tick <= end:
                raise ValueError("Construction evidence outside committed segment")
            actors, tiles, seen = set(), set(), set()
            count = None
            for _, order, row in group:
                if order == 0:
                    if tick <= start:
                        raise ValueError("Construction work outside segment")
                    self.work(row, tick, actors, tiles)
                elif order == 1:
                    if tick <= start and row["event_kind"] != "repaired":
                        raise ValueError("Construction event outside segment")
                    self.event(row, tick)
                elif order == 2:
                    self.snapshot(row, seen)
                else:
                    if count is not None:
                        raise ValueError("Duplicate construction snapshot boundary")
                    count = uint(row["site_count"], "site count")
            if count is not None:
                if count != len(self.sites) or seen != set(self.sites):
                    raise ValueError("Incomplete construction snapshot")
                if first is None:
                    first = tick
                last = tick
            elif seen:
                raise ValueError("Construction samples lack count boundary")
        if first != start or last != end:
            raise ValueError("Missing construction segment boundary")
