"""Actual self-manufactured garments: one paid assembly and material debit."""
from observatory_evidence import rows, uint
U64 = (1 << 64) - 1


def receipts(folder, prefix):
    fields = ("tick", "actor_id", "community_id", "tile", "stone_before",
              "stone_after", "made_total", "personal_made")
    previous = 0
    for row in rows(folder / f"{prefix}.clothing-work.csv", fields):
        tick, actor, community, tile, before, after, made, personal = (
            uint(row[k], k, U64) for k in fields)
        if (tick <= previous or actor < 3 or not community or tile >= 6000 or
                not 1 <= before <= 65535 or after != before-1 or not made or not personal):
            raise ValueError("Invalid garment assembly")
        previous = tick
        yield tick, actor, made, personal
