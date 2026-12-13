"""Replay finite local implements and match every use to actual garment assembly."""
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint
from audit_equipment_production import receipts as equipment_receipts

U64 = (1 << 64)-1
FIELDS = ("tick", "actor_id", "community_id", "tile", "kind", "stone_before",
          "stone_after", "tool_before", "tool_after")
STOCK = ("tick", "kind", "tile", "remaining", "crafted", "used")
DURABILITY = 8


def tool_transaction(row):
    """Validate one paid implement transaction using the writer's rules."""
    tick, actor, community, tile = (uint(row[k], k, U64) for k in FIELDS[:4])
    kind = row["kind"]
    a, b, old, new = (uint(row[k], k, 65535) for k in FIELDS[5:])
    if (not tick or actor < 3 or not community or tile >= 6000 or
            kind not in ("craft", "use", "repair") or
            (kind == "craft" and (not a or b != a-1 or old or new != DURABILITY)) or
            (kind == "repair" and (not a or b != a-1 or old != 1 or new != DURABILITY)) or
            (kind == "use" and (a != b or not 1 <= old <= DURABILITY or new != old-1))):
        raise ValueError("Invalid local implement receipt")
    return tick, actor, tile, kind, old, new, community


def tool_receipts(folder, prefix, version="3"):
    if version not in ("3", "4"):
        raise ValueError("Unsupported implement work version")
    previous = 0
    seen = set()
    for row in rows(folder / f"{prefix}.material-tools.csv", FIELDS):
        receipt = tool_transaction(row)
        tick, actor, _, kind, *_ = receipt
        if tick != previous:
            seen.clear()
        if actor in seen or (kind == "repair" and version != "4"):
            raise ValueError("Invalid local implement receipt")
        previous = tick
        seen.add(actor)
        yield receipt


class MaterialTools:
    def __init__(self, version="3"):
        self.version = version
        self.fields = STOCK + (("repairs", "restored") if version == "4" else ())
        self.stock = {}
        self.crafted = self.used = self.repairs = self.restored = 0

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
        if kind == "repair":
            self.repairs += 1
            self.restored += new-old

    def segment(self, folder, prefix, start, end, equipment=False, hunting=False):
        def garments():
            previous = 0
            for row in rows(folder / f"{prefix}.clothing-work.csv",
                            ("tick", "actor_id", "tile", "community_id")):
                record = tuple(uint(row[k], k, U64) for k in ("tick", "actor_id", "tile", "community_id"))
                if record[0] < previous:
                    raise ValueError("Nonchronological garment evidence")
                previous = record[0]
                yield record[0], 1, record[1:]

        from audit_cooperative_hunting import tool_rows
        sources = (((r[0], -1, r) for r in tool_rows(folder,prefix)) if hunting else iter(()),
                   ((r[0], 0, r) for r in tool_receipts(folder, prefix, self.version)), garments(),
                   ((r[0], 2, r) for r in equipment_receipts(folder, prefix, equipment)) if equipment else iter(()),
                   ((uint(r["tick"], "tick", U64), 3, r)
                    for r in rows(folder / f"{prefix}.material-tool-stocks.csv", self.fields)))
        first = last = previous = None
        for tick, group in groupby(merge(*sources, key=lambda x: (x[0], x[1])), key=lambda x: x[0]):
            if not start <= tick <= end or (previous is not None and tick <= previous):
                raise ValueError("Invalid implement chronology")
            previous = tick
            used, assembled = set(), set()
            boundary = False
            observed = {}
            for _, kind, record in group:
                if kind < 3 and tick <= start:
                    raise ValueError("Implement work at segment origin")
                if kind == -1:
                    # Actual paired harvest occurs before later material
                    # assembly. Preparation and use are distinct receipts.
                    self.apply(record)
                elif kind == 0:
                    self.apply(record)
                    if record[3] == "use":
                        used.add((record[1], record[2], record[6]))
                elif kind == 1:
                    if record in assembled:
                        raise ValueError("Duplicate garment receipt")
                    assembled.add(record)
                elif kind == 2:
                    tick_, actor, community, _, _, _, tile, _, _, old, new = record[:11]
                    if (actor, tile, community) in used:
                        raise ValueError("Duplicate implement use")
                    self.apply((tick_, actor, tile, "use", old, new, community))
                else:
                    tile, remaining, crafted, count = (uint(record[k], k, U64) for k in STOCK[2:])
                    repairs = uint(record["repairs"], "repairs", U64) if self.version == "4" else 0
                    restored = uint(record["restored"], "restored", U64) if self.version == "4" else 0
                    if record["kind"] == "boundary":
                        if boundary or tile or remaining or (crafted, count, repairs, restored) != (self.crafted, self.used, self.repairs, self.restored):
                            raise ValueError("Invalid implement boundary")
                        boundary = True
                    elif (record["kind"] != "stock" or not boundary or tile >= 6000 or
                          not 1 <= remaining <= DURABILITY or crafted or count or repairs or restored or tile in observed):
                        raise ValueError("Invalid local implement stock")
                    else:
                        observed[tile] = remaining
            if used != assembled:
                raise ValueError("Every garment must consume one real local tool use")
            if boundary:
                if observed != self.stock or sum(observed.values()) != self.crafted*DURABILITY+self.restored-self.used:
                    raise ValueError("Implement stock conservation failure")
                first = tick if first is None else first
                last = tick
        if first != start or last != end:
            raise ValueError("Missing implement segment boundaries")
