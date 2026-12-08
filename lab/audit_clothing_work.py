"""Actual garment assembly, versioned ownership and material debit."""
from observatory_evidence import rows, uint
U64 = (1 << 64) - 1


def receipts(folder, prefix, version="1", multiple=False):
    if version not in ("1", "2", "3", "4"):
        raise ValueError("Unsupported clothing receipt schema")
    fields = ("tick", "actor_id", "community_id", "tile", "stone_before",
              "stone_after", "made_total", "personal_made")
    if version in ("2", "3", "4"):
        fields += ("recipient_id", "recipient_received")
    if version == "4":
        fields += ("market_building_id",)
    previous = 0
    for row in rows(folder / f"{prefix}.clothing-work.csv", fields):
        tick, actor, community, tile, before, after, made, personal = (
            uint(row[k], k, U64) for k in fields[:8])
        if (not tick or tick < previous or (not multiple and tick == previous) or actor < 3 or not community or tile >= 6000 or
                not 0 <= before <= 65535 or (after != before if version in ("3", "4") else not before or after != before-1) or not made or not personal):
            raise ValueError("Invalid garment assembly")
        previous = tick
        if version in ("2", "3", "4"):
            recipient = uint(row["recipient_id"], "recipient", U64)
            received = uint(row["recipient_received"], "received", U64)
        else:
            if "recipient_id" in row or "recipient_received" in row:
                raise ValueError("Unexpected family clothing receipt schema")
            recipient, received = actor, personal
        if recipient < 3 or not received:
            raise ValueError("Invalid garment recipient")
        result = (tick, actor, made, personal, recipient, received)
        if version == "4":
            market = uint(row["market_building_id"], "market", U64)
            if market and (market >= tick or actor == recipient):
                raise ValueError("Invalid market garment issue")
            result += (market,)
        yield result
