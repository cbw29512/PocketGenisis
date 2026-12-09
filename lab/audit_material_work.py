"""Conserved material stocks and actual processing actions, not equipment."""
from observatory_evidence import rows, uint
from audit_clothing_work import receipts as garment_receipts
from audit_protective_work import COUNTERS, delta, receipts as protective_receipts

FIELDS = ("raw_stock", "prepared_stock", "raw_lots", "prepared_locations",
          "produced_total", "spoiled_total", "discarded_total", "converted_total",
          "water_used_total", "stone_used_total", "work_used_total")
U64 = (1 << 64) - 1
YIELD = (2, 1, 2, 3, 0, 0, 0)


def capacities(info):
    version = info.get("material_capacity_version")
    if version is None:
        if "raw_hide_slots" in info or "material_location_slots" in info:
            raise ValueError("Unexpected material capacity policy")
        return 64, 64
    if version != "1":
        raise ValueError("Unsupported material capacity policy")
    raw = uint(info["raw_hide_slots"], "raw hide slots", 65535)
    locations = uint(info["material_location_slots"], "material locations", 6000)
    if not raw or raw != uint(info["active_capacity"], "active capacity", 65535) or locations != 6000:
        raise ValueError("Material capacities do not match physical profile")
    return raw, locations


def validate(state, raw_slots=64, location_slots=64):
    raw, prepared, lots, locations, made, spoiled, discarded, converted, water, stone, work = (
        state[k] for k in FIELDS)
    if (state.get("protective_assemblies", 0) > state.get("protective_attempts", 0)
            or raw + spoiled + discarded + converted != made or
            prepared + state.get("garments_made", 0) + state.get("protective_hide", 0)
            + state.get("protective_hide_scrap", 0) != converted or water != converted or
            stone != converted or work != converted or
            not 0 <= lots <= raw_slots or not lots <= raw <= 3*lots or
            not 0 <= locations <= min(location_slots, prepared) or bool(locations) != bool(prepared)):
        raise ValueError("Invalid conserved raw/prepared material stocks")


def harvests(folder, prefix, start, end):
    """Normalize survival-clock receipts to the completed engine tick."""
    previous = start
    for row in rows(folder / f"{prefix}.animal-harvests.csv",
                    ("tick", "species", "source", "actor_id", "tile",
                     "animals_before", "animals_after", "meat_added")):
        tick = uint(row["tick"], "harvest tick", U64)
        species = uint(row["species"], "harvest species", 4)
        kind = row["source"]
        if (kind not in ("wild", "managed") or
                (kind == "managed" and species not in (3, 4)) or
                uint(row["actor_id"], "harvest actor", U64) == 0 or
                uint(row["tile"], "harvest tile", 5999) >= 6000 or
                not uint(row["meat_added"], "meat added") or
                uint(row["animals_before"], "before") != uint(row["animals_after"], "after")+1):
            raise ValueError("Invalid material source harvest")
        completed = tick + int(kind == "wild")
        if not start < completed <= end or completed < previous:
            raise ValueError("Harvest outside committed chronology")
        previous = completed
        yield completed, YIELD[species]


def conversions(folder, prefix, start, end, multiple=False):
    previous = start
    for row in rows(folder / f"{prefix}.material-work.csv",
                    ("tick", "actor_id", "community_id", "tile", "water_before", "water_after",
                     "stone_before", "stone_after", "converted_total")):
        tick = uint(row["tick"], "processing tick", U64)
        if (not start < tick <= end or tick < previous or (not multiple and tick == previous) or
                uint(row["actor_id"], "actor", U64) < 3 or
                not uint(row["community_id"], "community", U64) or
                uint(row["tile"], "tile", 5999) >= 6000 or
                any(uint(row[k+"_before"], k, 65535) != uint(row[k+"_after"], k, 65535)+1
                    for k in ("water", "stone"))):
            raise ValueError("Invalid paid material processing")
        previous = tick
        yield tick, uint(row["converted_total"], "conversion", U64)


def boundary(folder, prefix, start, end, previous, clothing_version=None, multiple=False,
             raw_slots=64, location_slots=64):
    """Check every snapshot against the receipts since the prior boundary.

    Two forward-only readers and one stock snapshot bound audit memory,
    regardless of how many harvests occurred over a long run.
    """
    source = iter(harvests(folder, prefix, start, end))
    work = iter(conversions(folder, prefix, start, end, multiple))
    harvest = next(source, None)
    conversion = next(work, None)
    produced = previous["produced_total"]
    converted = previous["converted_total"]
    garment = "garments_made" in previous
    protective = "protective_attempts" in previous
    fields = FIELDS + (("garments_made",) if garment else ()) + (COUNTERS if protective else ())
    attempts = iter(protective_receipts(folder, prefix, required=protective)) if protective else iter(())
    attempt = next(attempts, None)
    counters = {k: previous[k] for k in COUNTERS} if protective else {}
    if garment != bool(clothing_version):
        raise ValueError("Clothing evidence policy and stock schema disagree")
    clothes = iter(garment_receipts(folder, prefix, clothing_version, multiple)) if garment else iter(())
    garment_work = next(clothes, None)
    made = previous.get("garments_made", 0)
    final = None
    last_tick = None
    for row in rows(folder / f"{prefix}.materials.csv", ("tick", *fields)):
        tick = uint(row["tick"], "material tick", U64)
        state = {k: uint(row[k], k, U64) for k in fields}
        validate(state, raw_slots, location_slots)
        if not start <= tick <= end or (last_tick is not None and tick <= last_tick):
            raise ValueError("Invalid material snapshot chronology")
        if final is None:
            if tick != start or state != previous:
                raise ValueError("Missing material origin")
        elif any(state[k] < final[k] for k in fields[4:]):
            raise ValueError("Material lifetime counter regressed")
        while harvest is not None and harvest[0] <= tick:
            produced += harvest[1]
            harvest = next(source, None)
        while conversion is not None and conversion[0] <= tick:
            converted += 1
            if conversion[1] != converted:
                raise ValueError("Missing material conversion receipt")
            conversion = next(work, None)
        while garment_work is not None and garment_work[0] <= tick:
            if garment_work[0] <= start or garment_work[2] != made+1:
                raise ValueError("Garment receipt chronology mismatch")
            made += 1
            garment_work = next(clothes, None)
        while attempt is not None and attempt["tick"] <= tick:
            if attempt["tick"] <= start:
                raise ValueError("Protective attempt outside committed chronology")
            for key, value in delta(attempt).items():
                counters[key] += value
            attempt = next(attempts, None)
        if any(state[key] != value for key, value in counters.items()):
            raise ValueError("Protective material counters do not reconcile")
        if made != state.get("garments_made", 0):
            raise ValueError("Garment consumption mismatch")
        if produced != state["produced_total"]:
            raise ValueError("Material yield does not reconcile with actual harvests")
        if converted != state["converted_total"]:
            raise ValueError("Processing work does not reconcile with material stock")
        final, last_tick = state, tick
    if final is None or last_tick != end or harvest is not None or conversion is not None or garment_work is not None or attempt is not None:
        raise ValueError("Missing material final boundary or unconsumed receipts")
    return final
