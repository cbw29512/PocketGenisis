"""Check complete scheduled pulse accounting, not individual claim provenance."""
from collections import Counter
from observatory_evidence import rows, uint

FIELDS = ("tick", "pre_eligible", "pre_contested_tiles", "pre_contested_claimants",
          "late_pairs", "late_claimants")


def audit_pulses(info, segments, prefix, pairs, claimants):
    if info.get("conflict_observation_version") != "1":
        raise ValueError("Unsupported conflict observation policy")
    interval = uint(info["conflict_interval"], "interval")
    cap = uint(info["active_capacity"], "capacity")
    if not interval or not cap:
        raise ValueError("Invalid conflict observation limits")
    total = Counter()
    for start, end, folder in segments:
        expected = (start//interval + 1)*interval
        for raw in rows(folder/f"{prefix}.conflict-pulses.csv", FIELDS):
            r = {k: uint(raw[k], k) for k in FIELDS}
            tick = r["tick"]
            if tick != expected or tick > end:
                raise ValueError("Missing, duplicate or unscheduled conflict pulse")
            if not (2*r["pre_contested_tiles"] <= r["pre_contested_claimants"]
                    <= r["pre_eligible"] <= cap and
                    2*r["late_pairs"] <= r["late_claimants"] <= cap):
                raise ValueError("Impossible conflict pulse counts")
            if r["late_pairs"] != pairs.get(tick, 0) or r["late_claimants"] != claimants.get(tick, 0):
                raise ValueError("Conflict pulse disagrees with encounter receipts")
            for key in FIELDS[1:]:
                total[key] += r[key]
            total["pulses"] += 1
            expected += interval
        if expected <= end:
            raise ValueError("Missing scheduled conflict pulse")
    return {**{k: total[k] for k in ("pulses", *FIELDS[1:])},
            "scope": "projected_pre_action_claims_vs_recorded_late_pairs"}
