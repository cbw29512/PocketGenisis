"""Age-specific mortality and censored survival from aligned live-birth evidence."""
from collections import Counter, defaultdict

if __package__:
    from .demographic_cohorts import CAUSES
else:
    from demographic_cohorts import CAUSES

# Bands are reporting categories, not new age-related engine mechanics.
BANDS = ((0, 1), (1, 5), (5, 15), (15, 40), (40, 65), (65, 80), (80, None))


def estimate(people, year):
    """Exact age-band exposure and Kaplan-Meier survival; no founders."""
    if year <= 0:
        raise ValueError("Invalid calendar")
    exposure = Counter()
    deaths = defaultdict(Counter)
    events = defaultdict(lambda: [0, 0])
    excluded = 0
    count = 0
    for person in people:
        if person["id"] <= 2:
            continue
        age = person["last"] - person["birth"]
        if age < 0:
            raise ValueError("Invalid lifetime duration")
        if not person["live_birth"]:
            if not (person["dead"] and age == 0 and person["cause"] == "4"):
                raise ValueError("Unclassified delivery outcome")
            excluded += 1
            continue
        count += 1
        events[age][0 if person["dead"] else 1] += 1
        cause = CAUSES.get(person["cause"], "unavailable")
        for lo, hi in BANDS:
            label = f"{lo}-{hi-1}" if hi is not None else f"{lo}+"
            end = min(age, hi * year) if hi is not None else age
            exposure[label] += max(0, end - lo * year)
            if person["dead"] and age >= lo * year and (hi is None or age < hi * year):
                deaths[label][cause] += 1
    bands = {}
    for lo, hi in BANDS:
        label = f"{lo}-{hi-1}" if hi is not None else f"{lo}+"
        ticks = exposure[label]
        causes = dict(sorted(deaths[label].items()))
        n = sum(causes.values())
        bands[label] = {"exposure_ticks": ticks, "person_years": ticks / year,
                        "deaths": n, "causes": causes,
                        "deaths_per_1000_person_years": n * 1000 * year / ticks if ticks else None}
    # At tied ages, process deaths before censoring. Surviving citizens
    # contribute all observed exposure without being treated as deaths.
    risk = count
    survival = 1.0
    curve = []
    last = 0
    area = 0.0
    median = None
    for age, (dead, censored) in sorted(events.items()):
        area += survival * (age - last) / year
        if risk <= 0 or dead + censored > risk:
            raise ValueError("Invalid survival risk set")
        survival *= (risk - dead) / risk
        if median is None and survival <= 0.5:
            median = age / year
        curve.append({"age_ticks": age, "at_risk": risk, "deaths": dead,
                      "censored": censored, "survival": survival})
        risk -= dead + censored
        last = age
    return {"recorded_live_births": count, "excluded_ambiguous_deliveries": excluded,
            "age_bands": bands, "median_survival_years": median,
            "restricted_mean_years": area if count else None,
            "restricted_mean_horizon_years": last / year if count else None,
            "survival_curve": curve}
