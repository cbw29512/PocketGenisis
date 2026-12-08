"""Independent resource delta checks for paid fertilizer logistics."""
from observatory_evidence import rows, uint
STOCK = ("stored", "carried", "burden", "recovered", "applied", "fertility")
U64 = (1 << 64) - 1


def receipts(folder, prefix, version="1", *, ownership=False):
    if version not in ("1", "2"):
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
        if actor in actors or len(actors) >= 64:
            raise ValueError("Duplicate or excessive fertilizer workers on one tick")
        actors.add(actor)
        a, b = ({k: uint(row[f"{k}_{side}"], k, U64) for k in STOCK} for side in ("before", "after"))
        d = tuple(b[k] - a[k] for k in STOCK)
        if any(x["stored"] > 64 or x["carried"] > 4 or x["fertility"] > 100 for x in (a, b)) or a["fertility"] >= 40:
            raise ValueError("Invalid manure work stock")
        if task == 1:
            n = min(4, a["stored"])
            expected, valid = (-n, n, 0, 0, 0, 0), not a["carried"] and n > 0
        elif task == 2:
            expected, valid = (0, -1, 0, 0, 1, 4), a["carried"] > 0
        else:
            n = min(4, a["burden"])
            expected, valid = (0, n, -n, n, 0, 0), not a["carried"] and n > 0
        if not valid or d != expected:
            raise ValueError("Invalid manure work transaction")
        previous = tick
        receipt = (tick, actor, role, task, d[4], d[3])
        yield (*receipt, a["carried"], b["carried"]) if ownership else receipt
