"""Read-only sampled instability evidence; not physical thermodynamic entropy."""

METRICS = ("food", "water", "wildlife", "fish")


def summarize(rows, end, year):
    """Track stock drawdown and mortal collapse/recovery from actual samples.

    Decreases in stock are net changes, not measured decay or consumption.
    Transitions are sampled, not exact event times. Missing fields stay unknown.
    """
    if year <= 0 or end < 0:
        raise ValueError("Invalid observation calendar")
    state = {}
    previous_tick = None
    samples = max_gap = extinctions = recoveries = 0
    previous_population = None
    for row in rows:
        tick = int(row["tick"])
        if tick > end:
            break
        if tick < 0 or (previous_tick is not None and tick <= previous_tick):
            raise ValueError("Instability samples must advance in time")
        if previous_tick is not None:
            max_gap = max(max_gap, tick - previous_tick)
        previous_tick = tick
        samples += 1
        # Founder immortality must not mask mortal extinction.
        population = int(row["living"]) - 2
        if population < 0:
            raise ValueError("Missing immortal founders")
        if previous_population is not None:
            extinctions += int(previous_population > 0 and population == 0)
            recoveries += int(previous_population == 0 and population > 0
                              and extinctions > recoveries)
        previous_population = population
        values = {"mortal_population": population}
        values.update({name: int(row[name]) for name in METRICS
                       if row.get(name) not in (None, "")})
        for name, value in values.items():
            if value < 0:
                raise ValueError(f"Negative {name} sample")
            s = state.setdefault(name, {"first": value, "last": value,
                "peak": value, "minimum": value, "max_drawdown_units": 0,
                "max_drawdown_fraction": None, "sampled_net_decreases": 0,
                "sampled_net_increases": 0, "samples": 0})
            if s["samples"]:
                change = value - s["last"]
                s["sampled_net_decreases"] += max(0, -change)
                s["sampled_net_increases"] += max(0, change)
            s["last"] = value
            s["peak"] = max(s["peak"], value)
            s["minimum"] = min(s["minimum"], value)
            drop = s["peak"] - value
            s["max_drawdown_units"] = max(s["max_drawdown_units"], drop)
            if s["peak"]:
                fraction = drop / s["peak"]
                s["max_drawdown_fraction"] = max(
                    s["max_drawdown_fraction"] or 0.0, fraction)
            s["samples"] += 1
    if previous_tick != end:
        raise ValueError("Instability evidence not aligned to observation tick")
    return {
        "scope": "sampled_net_changes_not_physical_entropy",
        "samples": samples,
        "largest_sample_gap_years": max_gap / year if samples > 1 else None,
        "mortal_extinction_transitions": extinctions,
        "mortal_recovery_transitions": recoveries,
        "metrics": {name: state.get(name) if state.get(name, {}).get("samples") == samples
                    else None for name in ("mortal_population", *METRICS)},
    }
