"""Local publication of committed experimental world statistics.

No network, official launch, or simulation writes. The destination belongs
to a separate observer directory and the caller supplies a stable UUID.
"""
import argparse
import logging
import re
from datetime import datetime, timezone
from pathlib import Path
from uuid import UUID

from observatory_live_world import live_world
from observatory_snapshot import publish
from audit_personality_prefix import meta
from observatory_evidence import uint

LOG = logging.getLogger(__name__)
MAX_U64 = (1 << 64) - 1


def build_live_snapshot(root, world_id):
    world_id = str(UUID(world_id))
    result = live_world(root)
    checkpoint = result["checkpoint"]
    info = meta(root / "run.meta")
    revision = checkpoint["source_revision"]
    if (not re.fullmatch(r"[0-9a-f]{40}", revision)
            or info["source_revision"] != revision
            or any(info[key] != checkpoint[key] for key in
                   ("accepted_seed", "requested_seed", "profile_identity"))):
        raise ValueError("Live publication source identity mismatch")
    ticks_per_year = uint(info["ticks_per_year"], "ticks per year", MAX_U64)
    if not ticks_per_year:
        raise ValueError("Invalid calendar")
    # Publish only an explicit allowlist of existing statistics, not run
    # metadata, internal fingerprint details, or private filesystem paths.
    tick = checkpoint["tick"]
    summary = {k: v for k, v in result["metrics"].items()
               if k not in ("requested_seed", "accepted_seed", "rules_id",
                            "mechanic_bits", "cadence")}
    return {
        "manifest": {
            "schema_version": 2, "world_id": world_id,
            "rules_revision": revision, "tick": tick,
            "ticks_per_year": ticks_per_year,
            "snapshot_id": f"{world_id}:{tick}",
            "published_at_utc": datetime.now(timezone.utc).isoformat(),
            "status": "committed_snapshot", "world_kind": "experimental",
            "qualified_history_scope": "committed_local_world_summary",
            "accepted_seed": checkpoint["accepted_seed"],
            "requested_seed": checkpoint["requested_seed"],
            "profile_identity": checkpoint["profile_identity"],
        },
        "summary": summary,
        "unsupported_death_causes": result["unsupported_death_causes"],
    }


def publish_live(root, world_id, output):
    root = root.resolve(strict=True)
    target = output.resolve()
    # Never allow the observer to overwrite a checkpoint or raw receipt.
    if target.is_relative_to(root) or output.is_symlink():
        raise ValueError("Publication must be outside the simulation run directory")
    snapshot = build_live_snapshot(root, world_id)
    publish(snapshot, output)
    return snapshot["manifest"]["tick"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--world-id", required=True)
    args = parser.parse_args()
    try:
        tick = publish_live(args.root, args.world_id, args.output)
        LOG.info("Published local experimental checkpoint tick %s", tick)
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Live publication rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
