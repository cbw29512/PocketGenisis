"""Actual paid waste relocation, not disposal by disappearance."""
from observatory_evidence import rows, uint
FIELDS = ("tick", "event", "tile", "actor_id", "provider_id", "water_before",
          "water_after", "burden_before", "burden_after", "exposure_selected",
          "water_finder_level", "destination_plus_one", "waste_handler_level",
          "destination_before", "destination_after")

def paid_rows(folder, prefix):
    for r in rows(folder / f"{prefix}.pollution.csv", FIELDS):
        level = uint(r["waste_handler_level"], "waste level", 5)
        if not level:
            continue
        tick, actor, tile, to, before, after, old, new = (
            uint(r[k], k, (1 << 64)-1) for k in ("tick", "actor_id", "tile",
                  "destination_plus_one", "burden_before", "burden_after",
                  "destination_before", "destination_after"))
        if (not tick or actor < 3 or r["event"] != "6" or not to or to-1 == tile or
                not before or after != before-1 or old >= 32 or new != old+1 or
                any(r[k] != "0" for k in ("provider_id", "water_before", "water_after",
                                          "water_finder_level", "exposure_selected"))):
            raise ValueError("Invalid paid waste relocation")
        yield tick, actor, 15
