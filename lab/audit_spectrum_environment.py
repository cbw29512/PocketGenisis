"""Independent environmental impact audit over actual stock and building receipts."""
import csv
from audit_spectrum_prefix import footprint_tiles, impact_percent

FIELDS = ["tick", "building_id", "slot", "tile", "before", "after",
          "wear_before", "wear_after"]


def verify_forage(rows, eden, percent=50):
    lost = 0
    for row in rows:
        tile, before, after = (int(row[k]) for k in ("tile", "forage_before", "forage_after"))
        if not 0 <= before <= 100 or after != before - (0 if tile == eden else before*percent//100):
            raise ValueError("Invalid impact forage debit")
        lost += before-after
    return lost


def verify_shelters(rows, expected, tick, percent=50):
    actual = [(int(r["slot"]), int(r["building_id"]), int(r["tile"])) for r in rows]
    if actual != expected:
        raise ValueError("Missing, duplicate or foreign impact shelter")
    damage = 0
    for row in rows:
        before, after, wear, new = (int(row[k]) for k in ("before", "after", "wear_before", "wear_after"))
        if (int(row["tick"]) != tick or not 0 <= before <= 100 or
                after != before-before*percent//100 or not 0 <= wear <= new < 1 << 64 or
                new-wear != before-after):
            raise ValueError("Invalid impact shelter condition debit")
        damage += before-after
    return damage


def segment(path, prefix, start, end, impacts, stock_rows, eden, width, height, huts, d10=False):
    # Completed building IDs are immutable in this profile. Stream actual
    # completion events in phase order; never infer shelters from map tiles.
    rows = {}
    with (path / f"{prefix}.impact-shelters.csv").open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise ValueError("Missing impact shelter evidence schema")
        for row in reader:
            tick = int(row["tick"])
            if tick not in impacts:
                raise ValueError("Unscheduled impact shelter receipt")
            rows.setdefault(tick, []).append(row)
    forage = damage = 0
    with (path / f"{prefix}.buildings.csv").open(newline="", encoding="utf-8") as stream:
        events = iter(csv.DictReader(stream))
        event = next(events, None)
        def advance(through):
            nonlocal event
            while event is not None and int(event["tick"]) <= through:
                if event["event_kind"] == "completed" and event["building_kind"] == "Shelter":
                    slot, ident, tile = (int(event[k]) for k in ("site_slot", "building_local_id", "tile"))
                    if slot in huts or not start < int(event["tick"]) <= end or not 0 <= tile < width*height:
                        raise ValueError("Invalid shelter completion for impact audit")
                    huts[slot] = (ident, tile)
                event = next(events, None)
        for tick, (center, severity) in sorted(impacts.items()):
            advance(tick)
            footprint = set(footprint_tiles(center, width, height, severity, d10))
            expected = sorted((slot, ident, tile) for slot, (ident, tile) in huts.items()
                              if tile in footprint and tile != eden)
            percent = impact_percent(severity, d10)
            damage += verify_shelters(rows.pop(tick, []), expected, tick, percent)
            forage += verify_forage(stock_rows.get(tick, []), eden, percent)
        advance(end)
        if event is not None or rows:
            raise ValueError("Unmatched environmental evidence")
    # Actual rooted ledger also independently balances the destruction.
    first = last = None
    with (path / f"{prefix}.forage.csv").open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            tick, initial, stock, grown, eaten, cleared = (int(row[k]) for k in
                ("tick", "initial", "stock", "grown", "eaten", "cleared"))
            cordage = int(row.get("cordage", "0"))
            if min(initial, stock, grown, eaten, cleared, cordage) < 0 or initial+grown != stock+eaten+cleared+cordage:
                raise ValueError("Invalid rooted forage conservation")
            if last is not None and (tick <= last[0] or cleared < last[1]):
                raise ValueError("Rooted forage history regressed")
            last = (tick, cleared)
            if first is None:
                first = last
    if first is None or first[0] != start or last[0] != end or forage > last[1]-first[1]:
        raise ValueError("Impact forage missing from cumulative stock ledger")
    return forage, damage
