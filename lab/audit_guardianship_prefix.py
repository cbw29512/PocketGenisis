"""Stream guardian assignments against actual lifecycle and snapshot records."""
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint

U64 = (1 << 64) - 1
CARE = ("tick", "child_id", "previous_guardian_id", "guardian_id", "care")
LIFE = ("tick", "event", "pixel_id", "guardian", "birth_tick", "parent1", "parent2")


def audit(segments, info):
    if info.get("guardianship_evidence_version") != "1":
        raise ValueError("Unsupported guardianship evidence")
    prefix = f"seed-{info['requested_seed']}"
    # Only the current live population remains resident. The guardian ID may
    # refer to a deceased Pixel, but no deceased biography is kept in memory.
    live = {1: (0, 0, 0), 2: (0, 0, 0)}
    assignments = replacements = 0
    previous_end = 0
    for start, end, folder in segments:
        if start != previous_end or end <= start:
            raise ValueError("Discontinuous guardianship prefix")
        previous_end = end
        # Care records use the pre-advance world clock; lifecycle records
        # use the post-step clock. A care at segment origin belongs to its
        # first step, not the preceding committed checkpoint.
        streams = (
            ((uint(row["tick"], "care tick")+1, 0, row)
             for row in rows(folder / f"{prefix}.guardianship.csv", CARE)),
            ((uint(row["tick"], "Pixel tick"), 1, row)
             for row in rows(folder / f"{prefix}.pixels.csv", LIFE)),
        )
        boundaries = set()
        for tick, group in groupby(merge(*streams, key=lambda r: r[:2]), key=lambda r: r[0]):
            if not start <= tick <= end:
                raise ValueError("Guardianship record outside segment")
            changed, sampled = set(), set()
            for _, source, row in group:
                if source == 0:
                    child, old, new = (uint(row[k], k, U64) for k in CARE[1:4])
                    prior = live.get(child)
                    if (tick <= start or child < 3 or prior is None or child in changed
                            or old != prior[0] or new not in live or new == child
                            or new == old or old in live
                            or any(parent in live for parent in prior[1:])
                            or row["care"] not in ("food", "water")):
                        raise ValueError("Invalid guardianship transition or previous identity")
                    changed.add(child)
                    live[child] = (new, *prior[1:])
                    assignments += 1
                    replacements += bool(old)
                    continue
                ident, guardian, born, p1, p2 = (
                    uint(row[k], k, U64) for k in LIFE[2:])
                event = row["event"]
                if not ident or born > tick:
                    raise ValueError("Invalid guardianship lifecycle chronology")
                if ident <= 2:
                    if event != "sample" or (guardian, p1, p2) != (0, 0, 0):
                        raise ValueError("Invalid founder guardianship")
                elif event in ("birth", "creation"):
                    if ident in live or guardian or born != tick:
                        raise ValueError("Invalid initial guardianship")
                    live[ident] = (0, p1, p2)
                elif event == "death" and born == tick and ident not in live:
                    # Fatal delivery: no live caregiver assignment is possible.
                    if guardian:
                        raise ValueError("Invalid fatal-delivery guardianship")
                elif event not in ("sample", "death") or live.get(ident) != (guardian, p1, p2):
                    raise ValueError("Pixel guardian state disagrees with committed transitions")
                if event == "death":
                    live.pop(ident, None)
                elif event == "sample":
                    if ident in sampled:
                        raise ValueError("Duplicate guardianship boundary sample")
                    sampled.add(ident)
            if tick in (start, end):
                if sampled != live.keys():
                    raise ValueError("Incomplete guardianship boundary census")
                boundaries.add(tick)
        if boundaries != {start, end}:
            raise ValueError("Missing guardianship boundary census")
    return {"scope": "guardian_receipts_replayed_against_Pixel_lifecycle",
            "assignments": assignments, "replacements": replacements,
            "living_mortals": len(live)-2}
