"""Age-specific mortality exposure from aligned authoritative lifetime records.

Rates describe observed person-time, not a causal technology effect or a
prediction of unrestricted life expectancy. No engine mutation.
"""
from collections import Counter

# Half-open age bands. The final band is open-ended, not an age cap.
EDGES = (0, 1, 5, 15, 25, 45, 65, 80, 100)
LABELS = ("under1", "1_to_4", "5_to_14", "15_to_24", "25_to_44",
          "45_to_64", "65_to_79", "80_to_99", "100_plus")


def summarize_age_exposure(people, end, year, start=0):
    """Count exact tick exposure and deaths within (start, end].

    Birth/death at the world origin is included when start is zero.
    All other boundary deaths belong to the earlier observation window.
    The caller supplies aligned lifetime histories, including archived dead.
    """
    if year <= 0 or not 0 <= start <= end:
        raise ValueError("Invalid mortality observation window")
    exposure = [0] * len(EDGES)
    deaths = [Counter() for _ in EDGES]
    seen = set()
    for p in people:
        ident = p["id"]
        if ident < 3:
            continue
        if ident in seen:
            raise ValueError(f"Duplicate mortal identity: {ident}")
        seen.add(ident)
        birth, last = p["birth"], p["last"]
        if not 0 <= birth <= last <= end or (not p["dead"] and last != end):
            raise ValueError(f"Unaligned lifetime: {ident}")
        initial = p.get("initial", 0)
        created = p.get("origin") == "creation"
        if (type(initial) is not int or initial != (18 if created else 0)
                or (created and p["live_birth"])):
            raise ValueError(f"Invalid biological age origin: {ident}")
        if not p["live_birth"] and not created:
            # Fatal deliveries are ambiguous; never silently treat an
            # unrecorded birth as a live birth or discard unrelated deaths.
            if not (p["dead"] and birth == last and str(p.get("cause")) == "4"):
                raise ValueError(f"Missing live-birth evidence: {ident}")
            continue
        left = max(start, birth)
        right = last
        # Creation at biological age 18 does not create 18 years of exposure.
        biological_origin = birth - initial * year
        for i, edge in enumerate(EDGES):
            age_start = biological_origin + edge * year
            age_end = biological_origin + EDGES[i + 1] * year if i + 1 < len(EDGES) else right
            exposure[i] += max(0, min(right, age_end) - max(left, age_start))
        if p["dead"] and (start < last or start == last == 0):
            age = (last - biological_origin) // year
            i = max(i for i, edge in enumerate(EDGES) if edge <= age)
            deaths[i][str(p.get("cause") or "unavailable")] += 1

    rows = {}
    for label, ticks, causes in zip(LABELS, exposure, deaths):
        count = sum(causes.values())
        # Zero exposure can legitimately contain an instantaneous death;
        # never report a rate of zero or divide by zero in that case.
        rate = lambda n: round(n * 1000 * year / ticks, 6) if ticks else None
        rows[label] = {
            "person_ticks": ticks,
            "pixel_years": round(ticks / year, 6),
            "deaths": count,
            "deaths_per_1000_pixel_years": rate(count),
            "deaths_by_cause": dict(sorted(causes.items())),
            "cause_rates_per_1000_pixel_years": {
                cause: rate(n) for cause, n in sorted(causes.items())
            },
        }
    return {"start_tick": start, "end_tick": end, "ticks_per_year": year,
            "age_bands": rows, "total_person_ticks": sum(exposure),
            "total_deaths": sum(sum(c.values()) for c in deaths)}
