"""Conserved material stocks and actual processing actions, not equipment."""
from observatory_evidence import rows, uint

FIELDS = ("raw_stock", "prepared_stock", "raw_lots", "prepared_locations",
          "produced_total", "spoiled_total", "discarded_total", "converted_total",
          "water_used_total", "stone_used_total", "work_used_total")
U64 = (1 << 64) - 1
YIELD = (2, 1, 2, 3, 0, 0, 0)


def validate(state):
    raw, prepared, lots, locations, made, spoiled, discarded, converted, water, stone, work = (
        state[k] for k in FIELDS)
    if (raw + spoiled + discarded + converted != made or
            prepared != converted or water != converted or
            stone != converted or work != converted or
            not 0 <= lots <= 64 or not lots <= raw <= 3*lots or
            not 0 <= locations <= min(64, prepared) or bool(locations) != bool(prepared)):
        raise ValueError("Invalid conserved raw/prepared material stocks")


def boundary(folder, prefix, start, end, previous):
    first = final = None
    last_tick = None
    for row in rows(folder / f"{prefix}.materials.csv", ("tick", *FIELDS)):
        tick = uint(row["tick"], "material tick", U64)
        state = {k: uint(row[k], k, U64) for k in FIELDS}
        validate(state)
        if not start <= tick <= end or (last_tick is not None and tick <= last_tick):
            raise ValueError("Invalid material snapshot chronology")
        if first is None:
            if tick != start or state != previous:
                raise ValueError("Missing material origin")
            first = state
        elif any(state[k] < final[k] for k in FIELDS[4:]):
            raise ValueError("Material lifetime counter regressed")
        final, last_tick = state, tick
    if first is None or last_tick != end:
        raise ValueError("Missing material final boundary")
    produced = 0
    for row in rows(folder / f"{prefix}.animal-harvests.csv",
                    ("tick", "species", "source", "actor_id", "animals_before", "animals_after")):
        tick = uint(row["tick"], "harvest tick", U64)
        species = uint(row["species"], "harvest species", 4)
        kind = row["source"]
        if (kind not in ("wild", "managed") or
                not (start <= tick < end if kind == "wild" else start < tick <= end) or
                uint(row["actor_id"], "harvest actor", U64) == 0 or
                uint(row["animals_before"], "before") != uint(row["animals_after"], "after")+1):
            raise ValueError("Invalid material source harvest")
        produced += YIELD[species]
    if produced != final["produced_total"]-first["produced_total"]:
        raise ValueError("Material yield does not reconcile with actual harvests")
    converted = first["converted_total"]
    last_work = start
    for row in rows(folder / f"{prefix}.material-work.csv",
                    ("tick", "actor_id", "community_id", "tile", "water_before", "water_after",
                     "stone_before", "stone_after", "converted_total")):
        tick = uint(row["tick"], "processing tick", U64)
        if (not last_work < tick <= end or uint(row["actor_id"], "actor", U64) < 3 or
                not uint(row["community_id"], "community", U64) or
                uint(row["tile"], "tile", 5999) >= 6000 or
                any(uint(row[k+"_before"], k, 65535) != uint(row[k+"_after"], k, 65535)+1
                    for k in ("water", "stone"))):
            raise ValueError("Invalid paid material processing")
        converted += 1
        if uint(row["converted_total"], "conversion", U64) != converted:
            raise ValueError("Missing material conversion receipt")
        last_work = tick
    if converted != final["converted_total"]:
        raise ValueError("Processing work does not reconcile with material stock")
    return final
