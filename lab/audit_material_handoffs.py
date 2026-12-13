"""Replay actual local material conversion, assembly and paid handoffs."""
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint
from audit_equipment_production import receipts as equipment_receipts

U64 = (1 << 64) - 1
HANDOFF = ("tick", "actor_id", "community_id", "recipient_id", "kind",
           "source", "destination", "source_before", "source_after")
LOCATION = ("tick", "kind", "tile", "prepared", "cordage")


def handoffs(folder, prefix, version="1"):
    if version not in ("1", "2"):
        raise ValueError("Unsupported material transport version")
    fields = HANDOFF + (("goal", "destination_before") if version == "2" else ())
    previous = 0
    actors = set()
    for row in rows(folder / f"{prefix}.material-handoffs.csv", fields):
        tick, actor, community, recipient, kind, source, dest, before, after = (
            uint(row[k], k, U64) for k in HANDOFF)
        if tick != previous:
            actors.clear()
        if (not tick or tick < previous or actor < 3 or actor in actors or not community or
                recipient < 3 or kind not in (1, 2) or max(source, dest) >= 6000 or
                abs(source % 100 - dest % 100) + abs(source // 100 - dest // 100) != 1 or
                not 1 <= before <= 65535 or after != before-1):
            raise ValueError("Invalid material handoff identity or debit")
        previous = tick
        actors.add(actor)
        record = (tick, actor, recipient, kind, source, dest, before, after)
        if version == "2":
            goal = uint(row["goal"], "transport goal", 5999)
            dest_before = uint(row["destination_before"], "destination stock", 65534)
            if goal == source or (goal == dest and dest_before):
                raise ValueError("Invalid transport goal or destination stock")
            record += (goal, dest_before)
        yield record


class MaterialLocations:
    """Retain only current stock per physical tile across segments."""
    def __init__(self, version="1", demand=False):
        if version not in ("1", "2"):
            raise ValueError("Unsupported material location version")
        self.version = version
        self.demand = demand
        self.stock = {}
        self.transfers = 0

    def change(self, tile, h, b):
        old = self.stock.get(tile, (0, 0))
        new = (old[0]+h, old[1]+b)
        if not all(0 <= x <= 65535 for x in new):
            raise ValueError("Local material balance out of range")
        if any(new):
            self.stock[tile] = new
        else:
            self.stock.pop(tile, None)

    def transfer(self, record):
        _, _, _, kind, source, dest, before, after = record[:8]
        a = self.stock.get(source, (0, 0))
        b = self.stock.get(dest, (0, 0))
        k = kind-1
        if a[k] != before or a[1-k] or after != before-1:
            raise ValueError("Material source debit does not reconcile")
        if self.version == "1":
            if len(record) != 8 or b[k] or not b[1-k]:
                raise ValueError("Material handoff lacks complementary stock")
        else:
            if len(record) != 10:
                raise ValueError("Missing physical route evidence")
            goal, dest_before = record[8:]
            target = self.stock.get(goal, (0, 0))
            if (b[k] != dest_before or not target[1-k] or target[k] or
                    (goal != dest and b[1-k])):
                raise ValueError("Material transport destination does not reconcile")
        self.change(source, -int(k == 0), -int(k == 1))
        self.change(dest, int(k == 0), int(k == 1))
        self.transfers += 1

    def production(self, tile, kind, required, supplied):
        # Independent stock replay in the same physical cardinal neighborhood;
        # no duplicate reservation can claim a shortage already supplied.
        near = [tile]
        if tile%100: near.append(tile-1)
        if tile%100<99: near.append(tile+1)
        if tile>=100: near.append(tile-100)
        if tile<5900: near.append(tile+100)
        actual = sum(self.stock.get(t, (0, 0))[kind] for t in near)
        if not 0 <= supplied < required <= 4096 or actual != supplied:
            raise ValueError("Local material shortage does not reconcile to actual stock")
        self.change(tile, int(kind==0), int(kind==1))

    def segment(self, folder, prefix, start, end, equipment=False, baskets=False):
        def events(name, order):
            fields=("tick", "tile")
            if self.demand and order in (0,2):fields+=("demand_required","demand_supplied")
            for row in rows(folder / f"{prefix}.{name}.csv", fields):
                tile=uint(row["tile"], "tile", 5999)
                value=(tile,uint(row["demand_required"],"required",4096),
                       uint(row["demand_supplied"],"supplied",4096)) if self.demand and order in (0,2) else tile
                yield uint(row["tick"], "work tick"), order, value

        from audit_carrying import assemblies
        sources = (((r[0], -1, r) for r in assemblies(folder,prefix)) if baskets else iter(()),
                   events("material-work", 0), events("clothing-work", 1),
                   events("cordage-work", 2),
                   ((r[0], 3, r) for r in handoffs(folder, prefix, self.version)),
                   ((r[0], 4, r) for r in equipment_receipts(folder, prefix, equipment)) if equipment else iter(()),
                   ((uint(r["tick"], "stock tick"), 5, r)
                    for r in rows(folder / f"{prefix}.material-locations.csv", LOCATION)))
        first = last = None
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])), key=lambda x: x[0]):
            if not start <= tick <= end:
                raise ValueError("Local material evidence outside segment")
            boundary = False
            observed = {}
            for _, kind, value in group:
                if kind < 5 and tick <= start:
                    raise ValueError("Material work outside segment")
                if kind == -1:
                    _,tile,binding,_=value
                    if self.stock.get(tile,(0,0))[1]!=binding:
                        raise ValueError("Basket binding source does not reconcile")
                    self.change(tile,0,-1)
                elif kind == 0:
                    if self.demand:self.production(value[0],0,value[1],value[2])
                    else:self.change(value, 1, 0)
                elif kind == 1:
                    self.change(value, -1, -1)
                elif kind == 2:
                    if self.demand:self.production(value[0],1,value[1],value[2])
                    else:self.change(value, 0, 1)
                elif kind == 3:
                    self.transfer(value)
                elif kind == 4:
                    tile = value[6]
                    if self.stock.get(tile, (0, 0)) != (value[7], value[8]):
                        raise ValueError("Equipment input stock does not reconcile")
                    self.change(tile, -1, -1)
                else:
                    tile, h, b = (uint(value[k], k, 65535) for k in LOCATION[2:])
                    if value["kind"] == "boundary":
                        if boundary or tile or h or b:
                            raise ValueError("Invalid local material boundary")
                        boundary = True
                    elif (value["kind"] != "stock" or not boundary or tile >= 6000 or
                          tile in observed or not (h or b)):
                        raise ValueError("Invalid material location row")
                    else:
                        observed[tile] = (h, b)
            if boundary:
                if observed != self.stock:
                    raise ValueError("Local material snapshot does not reconcile")
                first = tick if first is None else first
                last = tick
        if first != start or last != end:
            raise ValueError("Missing material location boundary")
