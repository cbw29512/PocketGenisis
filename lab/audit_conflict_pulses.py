"""Check complete scheduled pulse accounting, not individual claim provenance."""
from collections import Counter
from observatory_evidence import rows, uint

FIELDS = ("tick", "pre_eligible", "pre_contested_tiles", "pre_contested_claimants",
          "late_pairs", "late_claimants")


def audit_pulse_stream(info, segments, prefix, aggregates):
    """Reconcile a sorted, single-pass stream of (tick, pairs, claimants)."""
    version = info.get("conflict_observation_version")
    if version not in ("1", "2"):
        raise ValueError("Unsupported conflict observation policy")
    groups = 2 if version == "2" else 1
    interval = uint(info["conflict_interval"], "interval")
    cap = uint(info["active_capacity"], "capacity")
    width = uint(info["map_width"], "width")
    height = uint(info["map_height"], "height")
    if interval != 600 or not cap or not width or not height:
        raise ValueError("Invalid conflict observation limits")
    total = Counter()
    # Hold at most one nonempty encounter aggregate ahead of the pulse.
    # The production caller supplies validated rows, not a lifetime map.
    pending = iter(aggregates)
    current = next(pending, None)
    previous_end = 0
    for start, end, folder in segments:
        if start != previous_end or end <= start:
            raise ValueError("Conflict pulse segments must form a continuous prefix")
        previous_end = end
        expected = (start//interval + 1)*interval
        for raw in rows(folder/f"{prefix}.conflict-pulses.csv", FIELDS):
            r = {k: uint(raw[k], k) for k in FIELDS}
            tick = r["tick"]
            if tick != expected or tick > end:
                raise ValueError("Missing, duplicate or unscheduled conflict pulse")
            if not (2*r["pre_contested_tiles"] <= r["pre_contested_claimants"]
                    <= r["pre_eligible"] <= cap and
                    2*r["late_pairs"] <= r["late_claimants"] <= cap and
                    r["pre_contested_tiles"] <= groups*width*height and
                    r["late_pairs"] <= groups*width*height and
                    bool(r["pre_contested_tiles"]) == bool(r["pre_contested_claimants"]) and
                    bool(r["late_pairs"]) == bool(r["late_claimants"])):
                raise ValueError("Impossible conflict pulse counts")
            if current is not None and current[0] < tick:
                raise ValueError("Encounter receipts have no matching scheduled pulse")
            if current is not None and current[0] == tick:
                _, pair_count, claimant_count = current
                if pair_count <= 0 or claimant_count < 2*pair_count:
                    raise ValueError("Impossible encounter aggregate")
                current = next(pending, None)
                if current is not None and current[0] <= tick:
                    raise ValueError("Duplicate or out-of-order encounter aggregate")
            else:
                pair_count = claimant_count = 0
            if (r["late_pairs"], r["late_claimants"]) != (pair_count, claimant_count):
                raise ValueError("Conflict pulse disagrees with encounter receipts")
            for key in FIELDS[1:]:
                total[key] += r[key]
            total["pulses"] += 1
            expected += interval
        if expected <= end:
            raise ValueError("Missing scheduled conflict pulse")
    if current is not None:
        raise ValueError("Encounter receipts have no matching scheduled pulse")
    return {**{k: total[k] for k in ("pulses", *FIELDS[1:])},
            "scope": "projected_pre_action_claims_vs_recorded_late_pairs"}


def audit_pulses(info, segments, prefix, pairs, claimants):
    """Compatibility adapter for existing small fixture maps."""
    keys = sorted(set(pairs) | set(claimants))
    return audit_pulse_stream(info, segments, prefix,
                              ((tick, pairs.get(tick, 0), claimants.get(tick, 0))
                               for tick in keys))
