"""Derive exclusive local affiliation independently from physical anchors."""
from heapq import merge
from itertools import groupby

from observatory_evidence import rows, uint
from audit_food_council import COUNCIL_COUNT

U64 = (1 << 64) - 1
MEMBERSHIP = ("polity_id", "polity_anchor_id", "polity_source")
BUILDINGS = ("tick", "building_local_id", "building_kind", "tile", "stage",
             "manager_id", "condition_percent", "occupied_beds", "polity_store_index",
             "polity_field_index", "polity_bed_1", "polity_bed_2")
COUNCILS = ("tick", "event", "council_slot", "formed", "chair_id", "store_id", "field_mask")


def derive(buildings, councils):
    """Return one authoritative membership per actual anchored citizen."""
    stores, fields, homes = {}, {}, {}
    for row in buildings:
        ident = uint(row["building_local_id"], "building ID", U64)
        tile = uint(row["tile"], "tile", 5999)
        store = uint(row["polity_store_index"], "store index", COUNCIL_COUNT)
        field = uint(row["polity_field_index"], "field index", 4)
        manager = uint(row["manager_id"], "manager", U64) if row["manager_id"] else 0
        beds = [uint(row[key], key, U64) for key in ("polity_bed_1", "polity_bed_2")]
        if (bool(store) != (row["building_kind"] == "Food store") or
                bool(field) != (row["building_kind"] == "Prepared field")):
            raise ValueError("Incorrect polity workplace anchor")
        if any(beds):
            if (row["building_kind"] != "Shelter" or row["stage"] != "complete" or
                    not uint(row["condition_percent"], "condition", 100) or
                    sum(bool(b) for b in beds) != uint(row["occupied_beds"], "occupied beds", 2)):
                raise ValueError("Invalid polity residence anchor")
            for member in beds:
                if member:
                    if member in homes:
                        raise ValueError("Duplicate polity residence")
                    homes[member] = ident, tile
        elif row["occupied_beds"] and uint(row["occupied_beds"], "occupied beds", 2):
            raise ValueError("Missing actual residence IDs")
        if row["stage"] != "complete":
            continue
        if store:
            if store-1 in stores:
                raise ValueError("Duplicate physical polity store")
            stores[store-1] = ident, tile, manager
        if field:
            if field-1 in fields:
                raise ValueError("Duplicate polity field")
            fields[field-1] = ident, tile, manager
    established, expected = {}, {}
    for slot, council in councils.items():
        formed, chair, store, mask = council
        site = stores.get(slot)
        if formed and site:
            established[slot] = site
            ident, _, manager = site
            if chair and (chair != manager or store != ident):
                raise ValueError("Council lacks actual storekeeper")
            if manager >= 3:
                if manager in expected:
                    raise ValueError("Duplicate polity workplace membership")
                expected[manager] = ident, ident, 1
        elif chair or store or mask:
            raise ValueError("Council lacks completed store")
    for slot, (_, chair, store, mask) in councils.items():
        for field in range(4):
            if not mask & (1 << field):
                continue
            site = fields.get(field)
            if not site or not chair or not site[2] or site[2] < 3:
                raise ValueError("Council lacks actual field member")
            if site[2] in expected:
                raise ValueError("Duplicate polity workplace membership")
            expected[site[2]] = store, site[0], 2
    for member, (anchor, tile) in homes.items():
        if member < 3 or member in expected:
            continue
        best = (9, COUNCIL_COUNT, 0)
        for slot, (ident, loc, _) in established.items():
            distance = abs(tile % 100-loc % 100)+abs(tile//100-loc//100)
            if distance <= 8 and (distance, slot, ident) < best:
                best = distance, slot, ident
        if best[2]:
            expected[member] = best[2], anchor, 3
    return expected


def segment(folder, prefix, start, end):
    def stream(name, columns, order, event=None):
        for row in rows(folder / f"{prefix}.{name}.csv", columns):
            if event is None or row["event"] == event:
                yield uint(row["tick"], "membership tick"), order, row
    sources = (stream("food-council", COUNCILS, 0, "boundary"),
               stream("building-samples", BUILDINGS, 1),
               stream("building-counts", ("tick", "site_count"), 2),
               stream("pixels", ("tick", "event", "pixel_id", *MEMBERSHIP), 3, "sample"))
    first = last = None
    final_count = 0
    for tick, group in groupby(merge(*sources, key=lambda r: (r[0], r[1])), key=lambda r: r[0]):
        if not start <= tick <= end:
            raise ValueError("Polity snapshot outside segment")
        councils, buildings, expected = {}, [], None
        count = None
        people = set()
        members = 0
        for _, order, row in group:
            if order == 0:
                slot = uint(row["council_slot"], "council slot", COUNCIL_COUNT-1)
                if slot in councils:
                    raise ValueError("Duplicate polity council snapshot")
                councils[slot] = tuple(uint(row[k], k, U64) for k in ("formed", "chair_id", "store_id", "field_mask"))
            elif order == 1:
                buildings.append(row)
            elif order == 2:
                if count is not None:
                    raise ValueError("Duplicate polity building count")
                count = uint(row["site_count"], "building count")
                if count != len(buildings) or len(councils) != COUNCIL_COUNT:
                    raise ValueError("Incomplete polity anchor snapshot")
                expected = derive(buildings, councils)
            else:
                if expected is None:
                    raise ValueError("Polity sample lacks physical anchors")
                member = uint(row["pixel_id"], "citizen ID", U64)
                if member in people:
                    raise ValueError("Duplicate sampled polity citizen")
                people.add(member)
                observed = tuple(uint(row[k], k, U64) for k in MEMBERSHIP)
                if observed != expected.pop(member, (0, 0, 0)):
                    raise ValueError("Polity membership does not reconcile to actual anchors")
                members += bool(observed[0])
        if expected is None or expected or not {1, 2} <= people:
            raise ValueError("Incomplete polity citizen snapshot")
        if first is None:
            first = tick
        last, final_count = tick, members
    if first != start or last != end:
        raise ValueError("Missing polity segment boundaries")
    return final_count
