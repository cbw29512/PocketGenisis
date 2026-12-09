"""Replay actual local material conversion, assembly and paid handoffs."""
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint
from audit_material_tools import tool_receipts
from audit_protective_work import receipts as protective_receipts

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


def ordered_assemblies(folder, prefix):
    """Use the shared implement stream's actual order within each tick.

    The other material work categories retain their existing phase order.
    Only the shared assembly phase can contain both types of consumption.
    Hold at most one tick of evidence, never the complete history.
    """
    def garments():
        for row in rows(folder / f"{prefix}.clothing-work.csv",
                        ("tick", "actor_id", "community_id", "tile")):
            tick, actor, community, tile = (uint(row[k], k, U64)
                                            for k in ("tick", "actor_id", "community_id", "tile"))
            yield tick, 1, (actor, tile, community)

    streams = (((r[0], 0, r) for r in tool_receipts(folder, prefix, "4")
                if r[3] == "use"), garments(),
               ((r["tick"], 2, r) for r in protective_receipts(folder, prefix, required=True)))
    for tick, group in groupby(merge(*streams, key=lambda x: (x[0], x[1])),
                               key=lambda x: x[0]):
        order, work = [], {}
        for _, kind, record in group:
            if kind == 0:
                order.append((record[1], record[2], record[6]))
                continue
            key = record if kind == 1 else (record["actor_id"], record["tile"], record["community_id"])
            if key in work:
                raise ValueError("Duplicate local assembly")
            work[key] = key[1] if kind == 1 else record
        if len(order) != len(work) or set(order) != set(work):
            raise ValueError("Assembly order cannot reconcile with paid tool uses")
        for key in order:
            yield tick, 1, work[key]


class MaterialLocations:
    """Retain only current stock per physical tile across segments."""
    def __init__(self, version="1"):
        if version not in ("1", "2"):
            raise ValueError("Unsupported material location version")
        self.version = version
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

    def protective(self, receipt):
        tile = receipt["tile"]
        before = (receipt["before_a"], receipt["before_b"])
        after = (receipt["after_a"], receipt["after_b"])
        if self.stock.get(tile, (0, 0)) != before:
            raise ValueError("Protective assembly local input mismatch")
        self.change(tile, after[0]-before[0], after[1]-before[1])

    def segment(self, folder, prefix, start, end, protective=False):
        def events(name, order):
            for row in rows(folder / f"{prefix}.{name}.csv", ("tick", "tile")):
                yield uint(row["tick"], "work tick"), order, uint(row["tile"], "tile", 5999)

        assemblies = (ordered_assemblies(folder, prefix) if protective
                      else events("clothing-work", 1))
        sources = (events("material-work", 0), assemblies,
                   events("cordage-work", 2),
                   ((r[0], 3, r) for r in handoffs(folder, prefix, self.version)),
                   ((uint(r["tick"], "stock tick"), 4, r)
                    for r in rows(folder / f"{prefix}.material-locations.csv", LOCATION)))
        first = last = None
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])), key=lambda x: x[0]):
            if not start <= tick <= end:
                raise ValueError("Local material evidence outside segment")
            boundary = False
            observed = {}
            for _, kind, value in group:
                if kind < 4 and tick <= start:
                    raise ValueError("Material work outside segment")
                if kind == 0:
                    self.change(value, 1, 0)
                elif kind == 1:
                    if isinstance(value, dict):
                        self.protective(value)
                    else:
                        self.change(value, -1, -1)
                elif kind == 2:
                    self.change(value, 0, 1)
                elif kind == 3:
                    self.transfer(value)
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
