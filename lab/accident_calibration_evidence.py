"""Validate independently reported occupational exposure and outcomes."""
import math

ROLES = frozenset(str(role) for role in range(4, 9))


def validate_role_exposure(evidence, paid_ticks):
    """Require exact role identity, integer counts and conserved exposure.

    The career auditor emits all five roles, including zeros. The accident
    auditor emits only observed roles. An absent role therefore means zero,
    but an unknown role or a malformed count must never be silently ignored.
    """
    role_counts = evidence["role_opportunities"]
    tracked = frozenset(paid_ticks) if isinstance(paid_ticks, dict) else frozenset()
    if (tracked not in (ROLES, ROLES | {"10"}, ROLES | {"9", "10"}) or
            not isinstance(role_counts, dict) or not set(role_counts) <= tracked):
        raise ValueError("Invalid accident exposure role schema")
    for counts in (paid_ticks, role_counts):
        if any(type(count) is not int or count < 0 for count in counts.values()):
            raise ValueError("Invalid accident exposure role count")
    opportunities = evidence["opportunities"]
    cancellations = evidence.get("role_cancellations", {})
    canceled = evidence.get("canceled_before_assessment", 0)
    completed = evidence.get("completed_paid_tasks", opportunities)
    if (not isinstance(cancellations, dict) or not set(cancellations) <= tracked or
            any(type(n) is not int or n < 0 for n in cancellations.values()) or
            type(canceled) is not int or canceled < 0 or sum(cancellations.values()) != canceled or
            type(completed) is not int or completed != sum(paid_ticks.values()) or
            type(opportunities) is not int or opportunities < 0 or
            opportunities + canceled != completed or sum(role_counts.values()) != opportunities or
            any(role_counts.get(role, 0) + cancellations.get(role, 0) != paid_ticks[role] for role in tracked)):
        raise ValueError("Accident exposure role counts do not reconcile")


def validate_accident_evidence(evidence, paid_ticks, summary, demographic, combined=False):
    """Cross-check independent records without inferring unobserved injuries."""
    validate_role_exposure(evidence, paid_ticks)
    if evidence["scope"] != "actual_completed_paid_task_exposure":
        raise ValueError("Invalid accident exposure scope")
    keys = ("accidents", "injuries", "fatalities", "damage")
    if any(type(evidence[key]) is not int or evidence[key] < 0 for key in keys):
        raise ValueError("Invalid accident outcome counts")
    accidents, injuries, fatalities, damage = (evidence[key] for key in keys)
    if (accidents != injuries + fatalities or accidents > evidence["opportunities"] or
            not accidents <= damage <= 100 * accidents or
            not math.isclose(evidence["expected_accidents"],
                             evidence["opportunities"] / 1000, rel_tol=1e-12)):
        raise ValueError("Invalid accident outcome conservation")
    for cause in ("wildlife_deaths", "accident_deaths", "violence_deaths",
                  "warfare_deaths", "disaster_deaths"):
        expected = fatalities if cause == "accident_deaths" else 0
        if combined and cause == "wildlife_deaths":
            expected = demographic["wildlife_evidence"]["fatalities"]
        if any(type(source[cause]) is not int or source[cause] != expected
               for source in (summary, demographic)):
            raise ValueError("Accident cause evidence does not reconcile")
