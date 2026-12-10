"""Validate abstract equipment capability classes, never manufacture an item.

A planned technology is not qualified production. A qualified capability is
not an owned item. Actual stock, labor and service admission remain with
the runtime owners. This module specifies the boundary without recipes.
"""
import logging

from lab.validate_technology_catalog import validate as validate_catalog

LOG = logging.getLogger(__name__)
REQUIRED_GATES = {
    "qualified_local_production_or_verified_delivered_asset",
    "conserved_abstract_inputs", "paid_manufacturing_labor",
    "unique_operational_asset", "qualified_operator", "actual_supply_and_maintenance",
}


def validate_equipment(catalog, registry):
    """Reject missing, duplicate or invented capability/asset references."""
    try:
        # Reuse the authoritative planned-tech graph validator. Duplicate
        # IDs, missing prerequisites, cycles and status-only unlock claims
        # must never be mistaken for a qualified equipment supply path.
        validate_catalog(catalog)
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
        return required - set(qualified)
    except (KeyError, TypeError, ValueError):
        LOG.exception("Equipment prerequisite lookup rejected")
        raise
