"""Audit a runner-verified unified MVP prefix, never a legacy comparison arm."""
import argparse
import json
import logging
from pathlib import Path

from audit_demographic_prefix import run as demographic
from audit_personality_prefix import run as personality, meta
from audit_career_positions import audit as positions
from audit_career_time import audit as careers
from audit_economic_work import audit as economy
from audit_retired_lifetime_prefix import reconcile_deaths
from audit_guardianship_prefix import audit as guardianship
from observatory_segment_prefix import committed_prefix
from audit_prospecting import audit as prospecting
from audit_recovery import audit as recovery
from audit_teaching_work import audit as teaching
from audit_portable_delivery import audit as deliveries
from audit_animal_tracking import audit as tracking
from audit_cooperative_hunting import audit as hunting
from audit_seasonal_observation import audit as seasonal
from audit_migration_routes import audit as routes
from audit_carrying import audit as carrying
from observatory_live_checkpoint import committed_checkpoint

LOG = logging.getLogger(__name__)
# Independent readers already own these actual transactions. Never infer
# a benefit from discovery or an aggregate population change alone.
def require_profile(info, revision):
    required = {"source_revision": revision, "prospecting_evidence_version": "1", "material_demand_version": "1", "service_demand_version": "1", "recovery_runtime_version": "4", "research_demand_version": "1", "teaching_work_version": "1", "career_work_time_version": "21", "carrying_version": "1", "migration_routes_version": "1", "seasonal_observation_version": "1", "cooperative_hunting_version": "1", "animal_tracking_version": "1", "portable_food_delivery_version": "1", "soil_demand_version": "1", "field_logistics_demand_version": "1", "manure_paid_work_version": "3", "planet_endowment_version": "1", "ordinary_technology_modifier_version": "2", "water_treatment_version": "2", "work_accident_version": "4", "predator_runtime_version": "2",
                "conflict_runtime_version": "5", "conflict_observation_version": "2",
                "construction_tool_audit_version": "1", "spectrum_impact_version": "8", "spectrum_rate_policy_version": "9",
                "disaster_personality_version": "1", "unified_preservation_version": "3", "cooking_effect_version": "1",
                "pollution_ledger_evidence_version": "5", "disease_episode_version": "3",
                "guardianship_evidence_version": "1", "residence_evidence_version": "1"}
    if any(info.get(key) != value for key, value in required.items()):
        raise ValueError("Unified profile or exact source identity mismatch")


def run(root, through, revision):
    info = meta(root / "run.meta")
    require_profile(info, revision)
    final = meta(root / f"final-{through}.meta")
    if final.get("status") != "complete" or int(final["tick"]) != through:
        raise ValueError("Incomplete unified run")
    for key in ("source_revision", "profile_identity", "requested_seed", "accepted_seed", "cadence"):
        if final[key] != info[key]:
            raise ValueError(f"Foreign final checkpoint: {key}")
    # Validate every declared receipt before independent semantic replay.
    # The terminal evidence must belong to the actual published checkpoint.
    checkpoint = committed_checkpoint(root, final_digest=True)
    if checkpoint["tick"] != through:
        raise ValueError("Unified final tick differs from published checkpoint")
    if final.get("schema") != "3":
        raise ValueError("Unsupported final evidence schema")
    for key in ("external_deaths", "external_history_fingerprint", "resident_deaths", "digest"):
        if final[key] != checkpoint[key]:
            raise ValueError(f"Unified checkpoint history mismatch: {key}")
    for code, value in enumerate(checkpoint["external_death_causes"], 1):
        if final[f"external_death_cause_{code}"] != value:
            raise ValueError("Unified checkpoint external cause mismatch")
    _, segments = committed_prefix(root, through, verify_all=True)
    if len(segments) != int(final["segments"]):
        raise ValueError("Unified segment count mismatch")
    archive = reconcile_deaths(root, segments, info, checkpoint)
    reports = {"demographic": demographic(root, through),
               "personality": personality(root, through),
               "positions": positions(root, through),
               "career_time": careers(root, through),
               "economy": economy(root, through),
               "retired_lifetime": archive,
               "guardianship": guardianship(segments, info),
               "prospecting": prospecting(segments, info),
               "recovery": recovery(segments, info, f"seed-{info['requested_seed']}"),
               "teaching": teaching(segments, info),
               "portable_deliveries": deliveries(segments, info),
               "animal_tracking": tracking(segments, info),
               "cooperative_hunting": hunting(segments, info),
               "seasonal_observation": seasonal(segments, info), "migration_routes": routes(segments, info), "carrying": carrying(segments, info)}
    for name in ("demographic", "positions", "career_time", "economy"):
        report = reports[name]
        if report.get("checkpoint_tick") != through or report.get("source_revision") != revision:
            raise ValueError(f"Foreign audit result: {name}")
    if reports["career_time"]["paid_ticks"].get("16", 0) != reports["portable_deliveries"]["paid_deliveries"]:
        raise ValueError("Forager work and actual portable delivery counts disagree")
    if reports["career_time"]["paid_ticks"].get("17", 0) != reports["animal_tracking"]["paid_observations"]:
        raise ValueError("Tracker work and actual observations disagree")
    if reports["career_time"]["paid_ticks"].get("18", 0) != reports["cooperative_hunting"]["paid_actions"]:
        raise ValueError("Hunter work and actual harvest actions disagree")
    if reports["career_time"]["paid_ticks"].get("21", 0) != reports["carrying"]["paid_actions"]:
        raise ValueError("Carrier work mismatch")
    if reports["career_time"]["paid_ticks"].get("20", 0) != reports["migration_routes"]["paid_guidance"]:
        raise ValueError("Route guidance paid work mismatch")
    if reports["career_time"]["paid_ticks"].get("19", 0) != reports["seasonal_observation"]["paid_observations"]:
        raise ValueError("Seasonal observer work differs from actual observations")
    people = reports["demographic"]
    if (reports["career_time"]["living_mortals"] != people["living"] - 2
            or people["living"] != checkpoint["living_mortals"] + 2
            or reports["guardianship"]["living_mortals"] != people["living"] - 2
            or people["deaths"] != int(checkpoint["external_deaths"]) + int(checkpoint["resident_deaths"])
            or people["births"] + people["created"] != int(checkpoint["next_pixel_id"]) - 3):
        raise ValueError("Checkpoint, career and demographic census disagree")
    # Stone-tool evidence is already independently reconciled by the
    # economic auditor. Report real coverage without promoting a catalog
    # node or implying a completed occupation was eliminated.
    tools = reports["economy"].get("construction_tools")
    if tools is None:
        raise ValueError("Missing construction tool transaction evidence")
    assisted, setup = tools.get("assisted", 0), tools.get("tool_setup_actions", 0)
    if tools.get("net_labor_saved", 0) != assisted-setup or tools.get("stone", 0) != setup:
        raise ValueError("Net labor or physical tool input discrepancy")
    return {"source_revision": revision, "checkpoint_tick": through,
            "profile_identity": info["profile_identity"], "reports": reports,
            "receipt_manifest_scope": "all_committed_declared_files_and_required_producers",
            "verified_segments": len(segments),
            "technology_observation": {"stone_tools": {
                "scope": "actual_construction_transaction_only",
                "coverage": "nonempty" if assisted and setup else "insufficient",
                "actual_crafted_tools": setup, "actual_assisted_actions": assisted,
                "net_action_savings": assisted-setup, "qualification": "not_certified"}},
            "release_certified": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("through", type=int)
    parser.add_argument("revision")
    args = parser.parse_args()
    try:
        print(json.dumps(run(args.root, args.through, args.revision), sort_keys=True))
        return 0
    except (OSError, ValueError, TypeError, KeyError, IndexError):
        LOG.exception("Unified qualification evidence refused")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
