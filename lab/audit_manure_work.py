"""Independent resource delta checks for paid fertilizer logistics."""
from observatory_evidence import rows, uint
STOCK = ("stored", "carried", "burden", "recovered", "applied", "fertility")
U64 = (1 << 64) - 1


def cargo_slots(info):
    """Legacy profiles retain their original limit; new profiles bind to live capacity."""
    if info.get("manure_cargo_lifecycle_version") not in ("5", "6"):
        if "manure_cargo_slots" in info:
            raise ValueError("Unexpected manure cargo capacity")
        return 64
    slots = uint(info["manure_cargo_slots"], "cargo slots", 65535)
    if not slots or slots != uint(info["active_capacity"], "active capacity", 65535):
        raise ValueError("Manure cargo capacity differs from live capacity")
    return slots


def receipts(folder, prefix, version="1", *, ownership=False, slots=64):
    if version not in ("1", "2", "3"):
        raise ValueError("Unsupported manure work version")
    fields = ("tick", "actor_id", "role_id", "community_id", "retained_level",
              "tile", "task", *(f"{key}_{side}" for key in STOCK for side in ("before", "after")))
    previous = -1
    actors = set()
    for row in rows(folder / f"{prefix}.manure-work.csv", fields):
        tick, actor, role, community, level, tile, task = (uint(row[k], k, U64) for k in fields[:7])
        if (not tick or tick < previous or (version == "1" and tick == previous) or actor < 3 or role != 5 or not community or
                not 1 <= level <= 5 or tile >= 6000 or task not in (1, 2, 3)):
            raise ValueError("Invalid manure work identity")
        if tick != previous:
            actors.clear()
        if actor in actors or len(actors) >= slots:
            raise ValueError("Duplicate or excessive fertilizer workers on one tick")
        actors.add(actor)
        a, b = ({k: uint(row[f"{k}_{side}"], k, U64) for k in STOCK} for side in ("before", "after"))
        d = tuple(b[k] - a[k] for k in STOCK)
        if any(x["stored"] > 64 or x["carried"] > 4 or x["fertility"] > 100 for x in (a, b)) or a["fertility"] >= 40:
            raise ValueError("Invalid manure work stock")
        limit = min(4, (40 - a["fertility"] + 3) // 4) if version == "3" else 4
        if task == 1:
            n = min(limit, a["stored"])
            expected, valid = (-n, n, 0, 0, 0, 0), not a["carried"] and n > 0
        elif task == 2:
            expected, valid = (0, -1, 0, 0, 1, 4), a["carried"] > 0
        else:
            n = min(limit, a["burden"])
            expected, valid = (0, n, -n, n, 0, 0), not a["carried"] and n > 0
        if not valid or d != expected:
            raise ValueError("Invalid manure work transaction")
        previous = tick
        receipt = (tick, actor, role, task, d[4], d[3])
        yield (*receipt, a["carried"], b["carried"]) if ownership else receipt


def death_drops(folder, prefix, slots=64):
    """Validate actual local burden and lifetime loss debits in tick order."""
    fields = ("tick", "actor_id", "tile", "units", "burden_before",
              "burden_after", "lost_before", "lost_after")
    previous, actor_before, lost_after = 0, 0, 0
    tiles = {}
    count = 0
    for row in rows(folder / f"{prefix}.manure-drops.csv", fields):
        tick, actor, tile, units, before, after, old, new = (
            uint(row[k], k, U64) for k in fields)
        if tick != previous:
            tiles.clear()
            count, actor_before = 0, 0
        if (not tick or tick < previous or actor < 3 or actor <= actor_before or
                tile >= 6000 or not 1 <= units <= 4 or after-before != units or
                new-old != units or old < lost_after or
                (count and old != lost_after) or
                (tile in tiles and before != tiles[tile]) or count >= slots):
            raise ValueError("Invalid fertilizer death-drop transaction")
        previous, actor_before, lost_after = tick, actor, new
        tiles[tile] = after
        count += 1
        yield tick, actor, tile, units
