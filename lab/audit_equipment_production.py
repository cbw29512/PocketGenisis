"""Actual abstract equipment production, independently replayed by stock owners."""
from observatory_evidence import rows, uint

U64 = (1 << 64) - 1
FIELDS = ("tick", "actor_id", "community_id", "organization_id", "asset_id",
          "manufactured_total", "tile", "prepared_before", "binding_before",
          "tool_before", "tool_after")


def receipts(folder, prefix, version="1"):
    # Older protective-only evidence remains readable. A mixed-output
    # profile must explicitly record the actual kind on every row.
    if version is True:
        version = "1"
    if version not in ("1", "2"):
        raise ValueError("Unsupported equipment receipt version")
    fields = FIELDS + (("equipment_kind",) if version == "2" else ())
    previous = asset = made = 0
    for row in rows(folder / f"{prefix}.equipment-production.csv", fields):
        record = tuple(uint(row[k], k, U64) for k in fields)
        if version == "2" and record[-1] not in (1, 2):
            raise ValueError("Unregistered equipment output kind")
        if version == "1" and "equipment_kind" in row:
            raise ValueError("Mixed equipment receipt requires version 2")
        tick, actor, community, organization, ident, total, tile, prepared, binding, old, new = record[:11]
        if (tick <= previous or actor < 3 or not community or not organization or
                ident <= asset or not total or total > ident or (made and total != made+1) or
                tile >= 6000 or not 1 <= prepared <= 65535 or not 1 <= binding <= 65535 or
                not 1 <= old <= 8 or new != old-1):
            raise ValueError("Invalid equipment production receipt")
        previous, asset, made = tick, ident, total
        yield record
