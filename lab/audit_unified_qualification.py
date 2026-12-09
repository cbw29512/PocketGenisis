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

LOG = logging.getLogger(__name__)
# Independent readers already own these actual transactions. Never infer
# a benefit from discovery or an aggregate population change alone.
def run(root, through, revision):
    info = meta(root / "run.meta")
    required = {"source_revision": revision, "work_accident_version": "4", "predator_runtime_version": "2",
                "conflict_runtime_version": "4", "conflict_observation_version": "2",
                "construction_tool_audit_version": "1", "spectrum_impact_version": "7", "spectrum_rate_policy_version": "5",
                "disaster_personality_version": "1", "unified_preservation_version": "1",
                "pollution_ledger_evidence_version": "3", "disease_episode_version": "1"}
    if any(info.get(key) != value for key, value in required.items()):
        raise ValueError("Unified profile or exact source identity mismatch")
    final = meta(root / f"final-{through}.meta")
    if final.get("status") != "complete" or int(final["tick"]) != through:
        raise ValueError("Incomplete unified run")
    for key in ("source_revision", "profile_identity", "requested_seed", "accepted_seed", "cadence"):
        if final[key] != info[key]:
            raise ValueError(f"Foreign final checkpoint: {key}")
    reports = {"demographic": demographic(root, through),
               "personality": personality(root, through),
               "positions": positions(root, through),
               "career_time": careers(root, through),
               "economy": economy(root, through)}
    for name in ("demographic", "positions", "career_time", "economy"):
        report = reports[name]
        if report.get("checkpoint_tick") != through or report.get("source_revision") != revision:
            raise ValueError(f"Foreign audit result: {name}")
    people = reports["demographic"]
    if reports["career_time"]["living_mortals"] != people["living"] - 2:
        raise ValueError("Career and demographic census disagree")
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
