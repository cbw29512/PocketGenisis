"""Validate independently reported per-role occupational exposure counts."""

ROLES = frozenset(str(role) for role in range(4, 9))


def validate_role_exposure(evidence, paid_ticks):
    """Require exact role identity, integer counts and conserved exposure.

    The career auditor emits all five roles, including zeros. The accident
    auditor emits only observed roles. An absent role therefore means zero,
    but an unknown role or a malformed count must never be silently ignored.
    """
    role_counts = evidence["role_opportunities"]
    if (not isinstance(paid_ticks, dict) or set(paid_ticks) != ROLES or
            not isinstance(role_counts, dict) or not set(role_counts) <= ROLES):
        raise ValueError("Invalid accident exposure role schema")
    for counts in (paid_ticks, role_counts):
        if any(type(count) is not int or count < 0 for count in counts.values()):
            raise ValueError("Invalid accident exposure role count")
    opportunities = evidence["opportunities"]
    if (type(opportunities) is not int or opportunities < 0 or
            sum(role_counts.values()) != opportunities or
            any(role_counts.get(role, 0) != paid_ticks[role] for role in ROLES)):
        raise ValueError("Accident exposure role counts do not reconcile")
