"""Conserved fictional cordage stock and actual paid vegetation conversion."""
from observatory_evidence import rows, uint

FIELDS = ("stock", "locations", "produced_total")
U64 = (1 << 64) - 1


def receipts(folder, prefix):
    fields = ("tick", "actor_id", "community_id", "tile", "biomass_before",
              "biomass_after", "produced_total")
    previous = 0
    for row in rows(folder / f"{prefix}.cordage-work.csv", fields):
        tick, actor, community, tile, before, after, produced = (uint(row[k], k, U64) for k in fields)
        if (tick <= previous or actor < 3 or not community or tile >= 6000 or
                not 1 <= before <= 100 or after != before-1 or not produced):
            raise ValueError("Invalid cordage work")
        previous = tick
        yield tick, actor, produced


def boundary(folder, prefix, start, end, previous):
    source = iter(receipts(folder, prefix))
    work = next(source, None)
    produced = previous["produced_total"]
    last = None
    final = previous
    for row in rows(folder / f"{prefix}.cordage.csv", ("tick", *FIELDS)):
        tick = uint(row["tick"], "tick", U64)
        observed = {k: uint(row[k], k, U64) for k in FIELDS}
        if (not start <= tick <= end or (last is None and (tick != start or observed != previous)) or
                (last is not None and tick <= last) or observed["stock"] != observed["produced_total"] or
                not 0 <= observed["locations"] <= min(64, observed["stock"]) or
                bool(observed["locations"]) != bool(observed["stock"])):
            raise ValueError("Invalid cordage inventory")
        while work is not None and work[0] <= tick:
            if work[0] <= start or work[2] != produced+1:
                raise ValueError("Invalid cordage chronology")
            produced += 1
            work = next(source, None)
        if produced != observed["produced_total"]:
            raise ValueError("Cordage receipt count mismatch")
        last, final = tick, observed
    if last != end or work is not None:
        raise ValueError("Incomplete cordage segment")
    return final
