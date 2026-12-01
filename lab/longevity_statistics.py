"""Read-only longevity and reproduction evidence from aligned Pixel histories.

Rule parameters are not inferred from outcomes. Ages are derived from the
authoritative tick calendar. Immortal founders are excluded from age statistics.
"""
from collections import Counter

HORIZONS = (1, 5, 18, 25, 45, 55, 70, 80, 100, 122, 150)


def summarize(people, end, year):
    """Summarize observed cohorts and parent ages; never feed back to the engine."""
    if year <= 0 or end < 0:
        raise ValueError("Invalid observation calendar")
    mortals = [p for p in people if p["id"] >= 3]
    by_id = {p["id"]: p for p in mortals}
    if len(by_id) != len(mortals):
        raise ValueError("Duplicate mortal identity")
    for p in mortals:
        if not 0 <= p["birth"] <= p["last"] <= end:
            raise ValueError("Invalid lifetime chronology")
        if not p["dead"] and p["last"] != end:
            raise ValueError("Unaligned living observation")
    live_births = [p for p in mortals if p["live_birth"]]
    dead = [p for p in live_births if p["dead"]]
    living = [p for p in live_births if not p["dead"]]
    # Exact restricted mean for fully observable birth cohorts. No extrapolation,
    # and no assumption that the youngest cohorts have the same mortality.
    restricted = {}
    for age in HORIZONS:
        horizon = age * year
        cohort = [p for p in live_births if end - p["birth"] >= horizon]
        n = len(cohort)
        restricted[str(age)] = {
            "eligible_live_births": n,
            "survived_through_age": sum(
                p["last"] - p["birth"] > horizon or
                (not p["dead"] and p["last"] - p["birth"] == horizon)
                for p in cohort),
            "mean_years_lived_up_to_age": round(
                sum(min(horizon, p["last"] - p["birth"]) for p in cohort)
                / (n * year), 6) if n else None,
        }
    # A full mean is known only for the observed closed cohort, not the
    # current population's future life expectancy.
    closed_mean = (
        round(sum(p["last"] - p["birth"] for p in dead) / (len(dead) * year), 6)
        if dead and not living else None
    )
    oldest = max(mortals, key=lambda p: (p["last"] - p["birth"], -p["id"]),
                 default=None)
    # Each delivered child contributes two parent observations. Founder
    # parenthood is counted separately; unknown parent ages stay unknown.
    parent_ages = []
    founder_parent_slots = unknown_parent_slots = 0
    ages_at_delivery = Counter()
    for child in mortals:
        for raw_id in child["parents"]:
            if raw_id in (None, "", "0", 0):
                unknown_parent_slots += 1
                continue
            parent_id = int(raw_id)
            if parent_id in (1, 2):
                founder_parent_slots += 1
                continue
            parent = by_id.get(parent_id)
            if parent is None:
                unknown_parent_slots += 1
                continue
            age_ticks = child["birth"] - parent["birth"]
            if age_ticks < 0 or parent["last"] < child["birth"]:
                raise ValueError("Invalid parent delivery chronology")
            parent_ages.append(age_ticks)
            ages_at_delivery[str(age_ticks // year)] += 1
    age_counts = Counter(str((p["last"] - p["birth"]) // year) for p in living)
    # Preserve cause codes from the actual archive. Do not infer a cause from
    # age, or silently turn missing evidence into a known death category.
    death_ages = {}
    for person in dead:
        cause = str(person.get("cause") or "unavailable")
        ages = death_ages.setdefault(cause, Counter())
        ages[str((person["last"] - person["birth"]) // year)] += 1
    return {
        "restricted_cohort_survival": restricted,
        "closed_observed_cohort_mean_lifespan_years": closed_mean,
        "unrestricted_life_expectancy_years": None,
        "right_censored_living_mortals": len(living),
        "oldest_recorded_mortal": {
            "id": oldest["id"], "age_years": (oldest["last"] - oldest["birth"]) / year,
            "alive": not oldest["dead"],
        } if oldest else None,
        "living_mortals_by_age": dict(sorted(age_counts.items(), key=lambda x: int(x[0]))),
        "live_birth_deaths_by_cause_code_and_age": {
            cause: dict(sorted(ages.items(), key=lambda x: int(x[0])))
            for cause, ages in sorted(death_ages.items())
        },
        "parent_delivery_age": {
            "mortal_parent_slots": len(parent_ages),
            "founder_parent_slots": founder_parent_slots,
            "unknown_parent_slots": unknown_parent_slots,
            "mean_mortal_age_years": round(sum(parent_ages) / (len(parent_ages) * year), 6)
            if parent_ages else None,
            "oldest_mortal_age_years": max(parent_ages) / year if parent_ages else None,
            "mortal_slots_by_age": dict(sorted(ages_at_delivery.items(), key=lambda x: int(x[0]))),
        },
        # Historical delivery logs do not record all conception attempts,
        # health/stock eligibility or the actual local aging capability.
        "conception_attempt_age_statistics": None,
        "local_biological_median_years": None,
        "local_reproductive_aging_gain_years": None,
        "local_fertility_end_age_years": None,
    }
