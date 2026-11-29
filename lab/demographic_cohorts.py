"""Demographic evidence helpers; no engine changes or survival feedback."""

from collections import Counter

AGES = (1, 2, 5, 15, 18, 45, 70)
CAUSES = {
    "1": "starvation", "2": "dehydration", "3": "old_age",
    "4": "childbirth", "5": "disease", "6": "parental_childbirth",
}


def cohort_evidence(people, end, year):
    """Keep delivery outcomes separate from recorded live births.

    Fixed cohort uses all live births old enough for age 70; if none,
    it uses the oldest supported requested horizon with any eligibility.
    Each row in that curve uses precisely the same birth denominator.
    """
    if year <= 0:
        raise ValueError("Invalid calendar")
    live = []
    ambiguous = 0
    for p in people:
        if p["live_birth"]:
            live.append(p)
        elif p["dead"] and p["last"] == p["birth"] and p["cause"] == "4":
            ambiguous += 1
        else:
            raise ValueError(f"Missing live-birth evidence for identity {p['id']}")
    by_id = {p["id"]: p for p in people}
    eligible = []
    horizon = None
    for age in reversed(AGES):
        eligible = [p for p in live if end - p["birth"] >= age * year]
        if eligible:
            horizon = age
            break
    curve = {}
    for age in AGES:
        if horizon is None or age > horizon:
            continue
        reached = sum(p["last"] - p["birth"] >= age * year for p in eligible)
        curve[str(age)] = {
            "eligible_births": len(eligible),
            "reached_age": reached,
            "survival_percent": round(100 * reached / len(eligible), 3),
        }

    # Same-tick parental deaths cannot be ordered from sampled CSV alone.
    # Recorded parent ID zero/missing is unknown, not evidence of orphaning.
    def parent_state(raw_id, death_tick):
        if raw_id is None or raw_id == "":
            return "unknown"
        ident = int(raw_id)
        if ident in (1, 2):
            return "alive"  # founders are immortal by contract
        parent = by_id.get(ident)
        if parent is None or parent["birth"] > death_tick:
            return "unknown"
        if parent["dead"] and parent["last"] < death_tick:
            return "dead"
        if parent["dead"] and parent["last"] == death_tick:
            return "same_tick_unknown"
        return "alive"

    parent_counts = Counter()
    infant_causes = Counter()
    for p in live:
        if not p["dead"] or p["last"] - p["birth"] >= year:
            continue
        infant_causes[CAUSES.get(p["cause"], "unavailable")] += 1
        states = [parent_state(raw, p["last"]) for raw in p["parents"]]
        if states.count("alive") == 2:
            label = "both_alive"
        elif "alive" in states and "dead" in states:
            label = "one_alive_one_dead"
        elif states.count("dead") == 2:
            label = "both_previously_dead"
        elif "alive" in states:
            label = "at_least_one_alive_other_unknown"
        else:
            label = "uncertain"
        parent_counts[label] += 1
    exposure = sum(p["last"] - p["birth"] for p in live) / year
    return {
        "recorded_live_births": len(live),
        "ambiguous_fatal_deliveries": ambiguous,
        "person_years": round(exposure, 4),
        "fixed_cohort_max_age": horizon,
        "fixed_cohort_survival": curve,
        "infant_deaths_by_cause": dict(sorted(infant_causes.items())),
        "infant_deaths_by_parent_status": dict(sorted(parent_counts.items())),
    }
