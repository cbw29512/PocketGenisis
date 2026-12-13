"""Paid source recognition uses the actual spatial water custody receipt."""
from observatory_evidence import rows, uint

FIELDS = ("tick", "event", "tile", "actor_id", "provider_id", "water_before",
          "water_after", "burden_before", "burden_after", "exposure_selected",
          "water_finder_level")

def paid_rows(folder, prefix):
    for r in rows(folder / f"{prefix}.pollution.csv", FIELDS):
        level = uint(r["water_finder_level"], "water finder level", 5)
        if not level:
            continue
        tick, recipient, provider = (uint(r[k], k, (1 << 64)-1)
                                     for k in ("tick", "actor_id", "provider_id"))
        before, after = (uint(r[k], k, 65535) for k in ("water_before", "water_after"))
        if (not tick or r["event"] != "4" or min(recipient, provider) < 3 or
                recipient == provider or before <= 12 or after != before-1 or
                r["burden_before"] != r["burden_after"] or r["exposure_selected"] != "0"):
            raise ValueError("Invalid paid water collection receipt")
        yield tick, provider, 14
