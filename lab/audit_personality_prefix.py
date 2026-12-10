"""Audit personality semantics in a previously manifest-verified segment prefix.

Pass the committed checkpoint tick from the trusted runner. This tool does not
decode or authenticate checkpoint bytes; never infer commitment from filenames.
"""
import argparse
import json
import logging
from pathlib import Path

from personality_lifetime_audit import Audit

LOG = logging.getLogger(__name__)


def meta(path):
    result = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        key, value = line.split("=", 1)
        if key in result:
            raise ValueError("duplicate metadata key")
        result[key] = value
    return result


def run(root, through):
    info = meta(root / "run.meta")
    if (info["personality_law_version"], info["parenthood_policy_version"]) != ("2", "1"):
        raise ValueError("unsupported personality policy")
    if through < 0:
        raise ValueError("negative checkpoint tick")
    seed = int(info["requested_seed"])
    genesis = "genesis_policy_version" in info
    if genesis and (info["genesis_policy_version"] not in ("7", "8") or
                    (info["genesis_cohort_size"], info["genesis_initial_age"]) != ("20", "18")):
        raise ValueError("unsupported Genesis policy")
    disaster = info.get("disaster_personality_version")
    if disaster not in (None, "1") or (disaster and not genesis):
        raise ValueError("unsupported disaster personality policy")
    war = info.get("strategic_war_evidence_version")
    if war not in (None, "1") or (war and not genesis):
        raise ValueError("unsupported strategic war evidence policy")
    audit = Audit(int(info["accepted_seed"]), genesis=genesis, disaster=disaster == "1",
                  spectrum_policy=info.get("spectrum_rate_policy_version", "2"), war=war == "1")
    segments = []
    for path in (root / "segments").glob("*.segment"):
        data = meta(path / "segment.meta")
        start, end = int(data["start_tick"]), int(data["end_tick"])
        if end > through:
            continue
        for key in ("requested_seed", "accepted_seed", "cadence", "source_revision",
                    "profile_identity", "rules_id", "mechanic_bits"):
            if data[key] != info[key]:
                raise ValueError("foreign segment metadata")
        segments.append((start, end, path))
    for start, end, path in sorted(segments):
        audit.segment(path / f"seed-{seed}", start, end)
    if audit.end != through:
        raise ValueError("segment prefix does not cover checkpoint tick")
    return {"scope": "semantic_replay_of_supplied_verified_prefix",
            "checkpoint_tick": through, "mortal_identities": audit.next_id-3,
            "living_mortals": len(audit.live), "receipts": audit.receipts,
            "changed": audit.changed, "unchanged": audit.receipts-audit.changed,
            "genesis_count": audit.generations, "created": 20*audit.generations}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", required=True, type=int)
    args = parser.parse_args()
    try:
        print(json.dumps(run(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Personality lifetime audit rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
