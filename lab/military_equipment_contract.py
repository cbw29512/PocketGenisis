"""Validate abstract equipment capability classes, never manufacture an item.

A planned technology is not qualified production. A qualified capability is
not an owned item. Actual stock, labor and service admission remain with
the runtime owners. This module specifies the boundary without recipes.
"""
import logging

LOG = logging.getLogger(__name__)
REQUIRED_GATES = {
    "qualified_local_production_or_verified_delivered_asset",
    "conserved_abstract_inputs", "paid_manufacturing_labor",
    "unique_operational_asset", "qualified_operator", "actual_supply_and_maintenance",
}


def validate_equipment(catalog, registry):
    """Reject missing, duplicate or invented capability/asset references."""
    try:
        nodes = {n["id"] for n in catalog["nodes"]}
        assets = {a for role in registry["roles"] for a in role["assets"]}
        policy = registry["equipment_policy"]
        if (policy["status"] != "planned" or policy["calibration_status"] != "unmeasured"
                or set(policy["admission"]) != REQUIRED_GATES
                or len(policy["admission"]) != len(REQUIRED_GATES)):
            raise ValueError("Invalid equipment admission contract")
        profiles = {}
        for row in policy["profiles"]:
            ident = row["id"]
            deps = row["requires"]
            if (not ident or ident in profiles or not row["label"]
                    or not deps or len(deps) != len(set(deps))
                    or not set(deps) <= nodes or row["asset"] not in assets):
                raise ValueError(f"Invalid equipment profile: {ident}")
            profiles[ident] = row
        if not profiles:
            raise ValueError("Empty equipment catalog")
        return profiles
    except (KeyError, TypeError, ValueError):
        LOG.exception("Equipment contract rejected")
        raise


def missing_production_capabilities(catalog, registry, profile, qualified):
    """Transitive local production prerequisites, not equipment admission.

    Qualified is supplied by a future evidence-backed local producer, never
    by a calendar, globally discovered flag or claimed finished-good delivery.
    Imported finished goods follow a separate verified custody path.
    """
    try:
        profiles = validate_equipment(catalog, registry)
        nodes = {n["id"]: n for n in catalog["nodes"]}
        required = set()
        pending = list(profiles[profile]["requires"])
        while pending:
            ident = pending.pop()
            if ident not in required:
                required.add(ident)
                pending.extend(nodes[ident]["requires"])
        known = set(qualified)
        if not known <= nodes.keys():
            raise ValueError("Unknown qualified production capability")
        return required - known
    except (KeyError, TypeError, ValueError):
        LOG.exception("Equipment prerequisite lookup rejected")
        raise


def production_gap_report(catalog, registry, technology_report):
    """Derive planning gaps from the audited runtime, never grant equipment.

    Mapped discovery rules are not qualified local production. Keep those
    two categories separate so the next producer can target actual gaps.
    """
    try:
        profiles = validate_equipment(catalog, registry)
        nodes = {row["id"] for row in catalog["nodes"]}
        coverage = technology_report["catalog_coverage"]
        mapped = {row["id"]: row["status"] for row in coverage}
        if (len(mapped) != len(coverage) or set(mapped) != nodes
                or any(status not in {"mapped_unqualified", "not_implemented"}
                       for status in mapped.values())
                or technology_report["qualified"] != 0):
            raise ValueError("Unsupported production qualification evidence")
        rows = []
        for ident in sorted(profiles):
            required = missing_production_capabilities(catalog, registry, ident, set())
            absent = sorted(dep for dep in required if mapped[dep] == "not_implemented")
            unqualified = sorted(required - set(absent))
            rows.append({
                "profile": ident,
                "missing_runtime_rules": absent,
                "mapped_unqualified": unqualified,
                "qualified_local_production": False,
                "equipment_admitted": False,
            })
        return rows
    except (KeyError, TypeError, ValueError):
        LOG.exception("Military production gap report rejected")
        raise
