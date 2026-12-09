"""Select only a checkpoint-verified PocketGenesis segment prefix.

The caller supplies the trusted runner's checkpoint tick. This read-only
reader verifies provenance and continuity, not checkpoint authenticity.
"""
import re
import zlib

from audit_personality_prefix import meta
from observatory_evidence import HAZARD_TABLES, active_hazard_causes

PROVENANCE = ("requested_seed", "accepted_seed", "cadence", "source_revision",
              "profile_identity", "rules_id", "mechanic_bits")


# The runner's unified profile publishes these selected transaction tables
# even when a segment has no matching events (header-only is valid).
# Mirror the unified runner's mandatory selected tables; do not require
# optional or legacy-only writers merely because a query knows their names.
UNIFIED_REQUIRED = frozenset((
    "pixels", "career-positions", "career-support", "farm-work", "livestock-work",
    "food-work", "food-withdrawals", "technology-tool-work", "buildings",
    "building-samples", "disease", "disease-rolls", "pollution", "food-council",
    "polity-membership", "animal-harvests", "material-work", "material-handoffs",
    "material-tools", "manure-work", "manure-drops", "cordage-work", "clothing-work",
))
# These producers are separately opt-in outside the unified host profile.
PROFILE_REQUIRED = {
    "polity-membership": "polity_membership_version",
    "food-council": "food_council_version",
    "water-treatment": "water_treatment_version",
    "recovery": "recovery_runtime_version",
}


def verify_selected_files(folder, data, names, required=()):
    """Check the runner's manifest only for files consumed by the query."""
    try:
        count = int(data["file_count"])
        if not 1 <= count <= 64:
            raise ValueError("Invalid segment file manifest count")
        declared = {}
        for i in range(count):
            name = data[f"file_{i}_name"]
            size = int(data[f"file_{i}_bytes"])
            crc = int(data[f"file_{i}_crc32"])
            if (not re.fullmatch(r"[A-Za-z0-9_.-]+", name)
                    or name in (".", "..", "segment.meta") or name in declared
                    or size < 0 or not 0 <= crc <= 0xFFFFFFFF):
                raise ValueError("Invalid segment file manifest entry")
            declared[name] = (size, crc)
    except (KeyError, ValueError) as exc:
        raise ValueError("Missing or invalid segment file manifest") from exc
    for name in names:
        path = folder / name
        if path.is_symlink():
            raise ValueError("Non-regular selected evidence file")
        if name not in declared:
            if name in required:
                raise ValueError(f"Missing required selected evidence: {name}")
            if path.exists():
                raise ValueError("Selected evidence contains an unlisted file")
            continue
        if not path.is_file():
            raise ValueError("Selected evidence file is missing or not regular")
        size, expected = declared[name]
        if name in required and not size:
            raise ValueError(f"Empty required selected evidence: {name}")
        crc, seen = 0, 0
        with path.open("rb") as stream:
            for block in iter(lambda: stream.read(65536), b""):
                crc = zlib.crc32(block, crc)
                seen += len(block)
        if seen != size or crc != expected:
            raise ValueError("Selected evidence file checksum or length mismatch")


def committed_prefix(root, through, evidence=()):
    if through <= 0:
        raise ValueError("A positive verified checkpoint tick is required")
    info = meta(root / "run.meta")
    segments = []
    for path in (root / "segments").glob("*.segment"):
        manifest = path / "segment.meta"
        if evidence and (path.is_symlink() or manifest.is_symlink()):
            raise ValueError("Non-regular segment evidence metadata")
        data = meta(manifest)
        start, end = int(data["start_tick"]), int(data["end_tick"])
        if end > through:
            continue
        if (data["schema"] != "2" or data["metrics_scope"] != "segment"
                or data["status"] not in ("year", "complete", "capacity_stop", "archive_boundary")
                or any(data[key] != info[key] for key in PROVENANCE)):
            raise ValueError("Foreign or invalid committed segment")
        if evidence:
            prefix = f"seed-{info['requested_seed']}"
            if not re.fullmatch(r"seed-[0-9]+", prefix):
                raise ValueError("Invalid requested seed in evidence metadata")
            # The writer adds this policy marker only to the unified MVP profile.
            active = active_hazard_causes(info)
            required = {f"{prefix}.{table}.csv" for table in evidence
                        if (table in UNIFIED_REQUIRED and "food_stock_evidence_version" in info)
                        or PROFILE_REQUIRED.get(table) in info
                        or HAZARD_TABLES.get(table) in active}
            verify_selected_files(path, data, (f"{prefix}.{table}.csv" for table in evidence),
                                  required)
        segments.append((start, end, path))
    previous = 0
    for start, end, _ in sorted(segments):
        if start != previous or not start < end <= through:
            raise ValueError("Gap or overlap in committed prefix")
        previous = end
    if previous != through:
        raise ValueError("Missing committed evidence")
    return info, sorted(segments)
