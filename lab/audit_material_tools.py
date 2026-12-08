"""Replay finite local implements and match every use to actual garment assembly."""
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint

U64 = (1 << 64)-1
FIELDS = ("tick", "actor_id", "community_id", "tile", "kind", "stone_before",
          "stone_after", "tool_before", "tool_after")
STOCK = ("tick", "kind", "tile", "remaining", "crafted", "used")
DURABILITY = 8


def tool_receipts(folder, prefix):
    previous = 0
    seen = set()
    for row in rows(folder / f"{prefix}.material-tools.csv", FIELDS):
        tick, actor, community, tile = (uint(row[k], k, U64) for k in FIELDS[:4])
        kind = row["kind"]
        a, b, old, new = (uint(row[k], k, 65535) for k in FIELDS[5:])
        if tick != previous:
            seen.clear()
        if (not tick or tick < previous or actor < 3 or not community or tile >= 6000 or
                actor in seen or kind not in ("craft", "use") or
                (kind == "craft" and (not a or b != a-1 or old or new != DURABILITY)) or
                (kind == "use" and (a != b or not 1 <= old <= DURABILITY or new != old-1))):
            raise ValueError("Invalid local implement receipt")
        previous = tick
        seen.add(actor)
        yield tick, actor, tile, kind, old, new, community


class MaterialTools:
    def __init__(self):
        self.stock = {}
        self.crafted = self.used = 0

    def apply(self, receipt):
        _, _, tile, kind, old, new, _ = receipt
        if old != self.stock.get(tile, 0):
            raise ValueError("Implement durability does not reconcile")
        if new:
            self.stock[tile] = new
        else:
            self.stock.pop(tile, None)
        self.crafted += int(kind == "craft")
        self.used += int(kind == "use")

    def segment(self, folder, prefix, start, end):
        def garments():
            previous = 0
            for row in rows(folder / f"{prefix}.clothing-work.csv",
                            ("tick", "actor_id", "tile", "community_id")):
                record = tuple(uint(row[k], k, U64) for k in ("tick", "actor_id", "tile", "community_id"))
                if record[0] < previous:
                    raise ValueError("Nonchronological garment evidence")
                previous = record[0]
                yield record[0], 1, record[1:]

        sources = (((r[0], 0, r) for r in tool_receipts(folder, prefix)), garments(),
                   ((uint(r["tick"], "tick", U64), 2, r)
                    for r in rows(folder / f"{prefix}.material-tool-stocks.csv", STOCK)))
        first = last = previous = None
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])), key=lambda x: x[0]):
            if not start <= tick <= end or (previous is not None and tick <= previous):
                raise ValueError("Invalid implement chronology")
            previous = tick
            used, assembled = set(), set()
            boundary = False
            observed = {}
            for _, kind, record in group:
                if kind < 2 and tick <= start:
                    raise ValueError("Implement work at segment origin")
                if kind == 0:
                    self.apply(record)
                    if record[3] == "use":
                        used.add((record[1], record[2], record[6]))
                elif kind == 1:
                    if record in assembled:
                        raise ValueError("Duplicate garment receipt")
                    assembled.add(record)
                else:
                    tile, remaining, crafted, count = (uint(record[k], k, U64) for k in STOCK[2:])
                    if record["kind"] == "boundary":
                        if boundary or tile or remaining or (crafted, count) != (self.crafted, self.used):
                            raise ValueError("Invalid implement boundary")
                        boundary = True
                    elif (record["kind"] != "stock" or not boundary or tile >= 6000 or
                          not 1 <= remaining <= DURABILITY or crafted or count or tile in observed):
                        raise ValueError("Invalid local implement stock")
                    else:
                        observed[tile] = remaining
            if used != assembled:
                raise ValueError("Every garment must consume one real local tool use")
            if boundary:
                if observed != self.stock or sum(observed.values()) != self.crafted*DURABILITY-self.used:
                    raise ValueError("Implement stock conservation failure")
                first = tick if first is None else first
                last = tick
        if first != start or last != end:
            raise ValueError("Missing implement segment boundaries")
