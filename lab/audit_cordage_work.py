"""Conserved fictional cordage stock and actual paid vegetation conversion."""
from observatory_evidence import rows, uint
from audit_clothing_work import receipts as garment_receipts
from audit_protective_work import receipts as protective_receipts

FIELDS = ("stock", "locations", "produced_total")
U64 = (1 << 64) - 1


def receipts(folder, prefix, multiple=False):
    fields = ("tick", "actor_id", "community_id", "tile", "biomass_before",
              "biomass_after", "produced_total")
    previous = 0
    for row in rows(folder / f"{prefix}.cordage-work.csv", fields):
        tick, actor, community, tile, before, after, produced = (uint(row[k], k, U64) for k in fields)
        if (not tick or tick < previous or (not multiple and tick == previous) or actor < 3 or not community or tile >= 6000 or
                not 1 <= before <= 100 or after != before-1 or not produced):
            raise ValueError("Invalid cordage work")
        previous = tick
        yield tick, actor, produced


def boundary(folder, prefix, start, end, previous, clothing_version=None, multiple=False,
             location_slots=64, protective=False, prior_garments=None):
    source = iter(receipts(folder, prefix, multiple))
    work = next(source, None)
    produced = previous["produced_total"]
    garment = "consumed_total" in previous
    fields = FIELDS + (("consumed_total",) if garment else ())
    if garment != bool(clothing_version):
        raise ValueError("Clothing evidence policy and stock schema disagree")
    clothes = iter(garment_receipts(folder, prefix, clothing_version, multiple)) if garment else iter(())
    garment_work = next(clothes, None)
    consumed = previous.get("consumed_total", 0)
    made = consumed if prior_garments is None else prior_garments
    attempts = iter(protective_receipts(folder, prefix, required=True)) if protective else iter(())
    attempt = next(attempts, None)
    last = None
    final = previous
    for row in rows(folder / f"{prefix}.cordage.csv", ("tick", *fields)):
        tick = uint(row["tick"], "tick", U64)
        observed = {k: uint(row[k], k, U64) for k in fields}
        if (not start <= tick <= end or (last is None and (tick != start or observed != previous)) or
                (last is not None and tick <= last) or observed["stock"] + observed.get("consumed_total", 0) != observed["produced_total"] or
                not 0 <= observed["locations"] <= min(location_slots, observed["stock"]) or
                bool(observed["locations"]) != bool(observed["stock"])):
            raise ValueError("Invalid cordage inventory")
        while work is not None and work[0] <= tick:
            if work[0] <= start or work[2] != produced+1:
                raise ValueError("Invalid cordage chronology")
            produced += 1
            work = next(source, None)
        while garment_work is not None and garment_work[0] <= tick:
            if garment_work[0] <= start or garment_work[2] != made+1:
                raise ValueError("Garment receipt chronology mismatch")
            consumed += 1
            made += 1
            garment_work = next(clothes, None)
        while attempt is not None and attempt["tick"] <= tick:
            if attempt["tick"] <= start:
                raise ValueError("Protective consumption outside segment")
            consumed += attempt["before_b"]-attempt["after_b"]
            attempt = next(attempts, None)
        if consumed != observed.get("consumed_total", 0):
            raise ValueError("Cordage consumption mismatch")
        if produced != observed["produced_total"]:
            raise ValueError("Cordage receipt count mismatch")
        last, final = tick, observed
    if last != end or work is not None or garment_work is not None or attempt is not None:
        raise ValueError("Incomplete cordage segment")
    return final
