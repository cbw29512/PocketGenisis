"""Select only a checkpoint-verified PocketGenesis segment prefix.

The caller supplies the trusted runner's checkpoint tick. This read-only
reader verifies provenance and continuity, not checkpoint authenticity.
"""
from audit_personality_prefix import meta

PROVENANCE = ("requested_seed", "accepted_seed", "cadence", "source_revision",
              "profile_identity", "rules_id", "mechanic_bits")


def committed_prefix(root, through):
    if through <= 0:
        raise ValueError("A positive verified checkpoint tick is required")
    info = meta(root / "run.meta")
    segments = []
    for path in (root / "segments").glob("*.segment"):
        data = meta(path / "segment.meta")
        start, end = int(data["start_tick"]), int(data["end_tick"])
        if end > through:
            continue
        if (data["schema"] != "2" or data["metrics_scope"] != "segment"
                or data["status"] not in ("year", "complete", "capacity_stop", "archive_boundary")
                or any(data[key] != info[key] for key in PROVENANCE)):
            raise ValueError("Foreign or invalid committed segment")
        segments.append((start, end, path))
    previous = 0
    for start, end, _ in sorted(segments):
        if start != previous or not start < end <= through:
            raise ValueError("Gap or overlap in committed prefix")
        previous = end
    if previous != through:
        raise ValueError("Missing committed evidence")
    return info, sorted(segments)
