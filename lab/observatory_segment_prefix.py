"""Select only a checkpoint-verified PocketGenesis segment prefix.

The caller supplies the trusted runner's checkpoint tick. This read-only
reader verifies provenance and continuity, not checkpoint authenticity.
"""
import re
import zlib

from audit_personality_prefix import meta
from observatory_evidence import HAZARD_TABLES, active_hazard_causes

# Keep in sync with tools/lab_full_run_manifest.hpp.
MAX_SEGMENT_FILES = 96

PROVENANCE = ("requested_seed", "accepted_seed", "cadence", "source_revision",
              "profile_identity", "rules_id", "mechanic_bits")


# The runner's unified profile publishes these selected transaction tables
# even when a segment has no matching events (header-only is valid).
# Mirror the unified runner's mandatory selected tables; do not require
# optional or legacy-only writers merely because a query knows their names.
UNIFIED_REQUIRED = frozenset((
    "pixels", "disaster", "career-positions", "career-support", "farm-work", "livestock-work",
    "food-work", "food-withdrawals", "technology-tool-work", "buildings",
    "building-samples", "disease", "disease-rolls", "pollution", "food-council",
    "polity-membership", "animal-harvests", "material-work", "material-handoffs",
    "material-tools", "manure-work", "manure-drops", "cordage-work", "clothing-work",
    "years", "events", "research-rolls",
))
# Full qualification covers the other mandatory runner tables as well.
# Keep individual queries selective; full audits must not omit aggregates.
UNIFIED_FULL_REQUIRED = UNIFIED_REQUIRED | frozenset((
    "world-events", "falls", "impact-stock", "impact-shelters", "forage",
    "disaster", "enclosure-stocks", "food-stocks", "building-counts",
    "services", "materials", "material-locations", "material-tool-stocks",
    "cordage", "years", "research",
))
# These producers are separately opt-in outside the unified host profile.
PROFILE_REQUIRED = {
    "portable-food-deliveries": "portable_food_delivery_version",
    "animal-tracking": "animal_tracking_version",
    "cooperative-hunting": "cooperative_hunting_version",
    "seasonal-observations": "seasonal_observation_version",
    "migration-routes": "migration_routes_version",
    "carrying-work": "carrying_version",
    "carrying-stocks": "carrying_version",
    "prospecting": "prospecting_evidence_version",
    "prospecting-state": "prospecting_evidence_version",
    "disease": "disease_episode_version",
    "residence": "residence_evidence_version",
    "guardianship": "guardianship_evidence_version",
    "polity-membership": "polity_membership_version",
    "food-council": "food_council_version",
    "equipment-production": "equipment_production_evidence_version",
    "military-service-events": "military_service_history_version",
    "war-participants": "strategic_war_evidence_version",
    "wars": "strategic_war_evidence_version",
    "water-treatment": "water_treatment_version",
    "recovery": "recovery_runtime_version",
    "conflicts": "conflict_runtime_version",
    "conflict-pulses": "conflict_runtime_version",
    "personality-events": "parenthood_policy_version",
    "genesis-events": "genesis_policy_version",
}


def verify_selected_files(folder, data, names, required=()):
    """Check selected files, or the complete declared directory if names is None."""
    try:
        count = int(data["file_count"])
        if not 1 <= count <= MAX_SEGMENT_FILES:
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
    if names is None:
        # Match the writer's complete directory contract, including non-CSV
        # evidence. A self-consistent reduced manifest cannot hide a producer.
        actual = set()
        for item in folder.iterdir():
            if item.is_symlink() or not item.is_file():
                raise ValueError("Non-regular committed evidence file")
            if item.name != "segment.meta":
                actual.add(item.name)
        if actual != set(declared):
            raise ValueError("Missing or unlisted committed evidence file")
        names = sorted(set(declared) | set(required))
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


def verify_segment_selection(info, path, data, evidence=(), *, verify_all=False, terminal_only=False):
    """Shared mandatory-producer selection for host and native journal readers."""
    prefix = f"seed-{info['requested_seed']}"
    if not re.fullmatch(r"seed-[0-9]+", prefix):
        raise ValueError("Invalid requested seed in evidence metadata")
    # The writer adds this policy marker only to the unified MVP profile.
    active = active_hazard_causes(info)
    selected = ((UNIFIED_FULL_REQUIRED | set(PROFILE_REQUIRED) | set(HAZARD_TABLES))
                if verify_all else evidence)
    required = {f"{prefix}.{table}.csv" for table in selected
                if terminal_only
                or (table in (UNIFIED_FULL_REQUIRED if verify_all else UNIFIED_REQUIRED)
                    and "food_stock_evidence_version" in info)
                or PROFILE_REQUIRED.get(table) in info
                or HAZARD_TABLES.get(table) in active}
    if verify_all:
        verify_selected_files(path, data, None, required)
    else:
        verify_selected_files(path, data, (f"{prefix}.{table}.csv" for table in evidence),
                              required)


def committed_prefix(root, through, evidence=(), *, verify_all=False, terminal_only=False):
    if verify_all and terminal_only:
        raise ValueError("Full manifest verification cannot be terminal-only")
    if through <= 0:
        raise ValueError("A positive verified checkpoint tick is required")
    info = meta(root / "run.meta")
    segments = []
    for path in (root / "segments").glob("*.segment"):
        manifest = path / "segment.meta"
        if (evidence or verify_all) and (path.is_symlink() or manifest.is_symlink()):
            raise ValueError("Non-regular segment evidence metadata")
        data = meta(manifest)
        start, end = int(data["start_tick"]), int(data["end_tick"])
        if end > through:
            continue
        if (data["schema"] != "2" or data["metrics_scope"] != "segment"
                or data["status"] not in ("year", "complete", "capacity_stop", "archive_boundary")
                or any(data[key] != info[key] for key in PROVENANCE)):
            raise ValueError("Foreign or invalid committed segment")
        if verify_all or (evidence and (not terminal_only or end == through)):
            verify_segment_selection(info, path, data, evidence, verify_all=verify_all,
                                     terminal_only=terminal_only)
        segments.append((start, end, path))
    previous = 0
    for start, end, _ in sorted(segments):
        if start != previous or not start < end <= through:
            raise ValueError("Gap or overlap in committed prefix")
        previous = end
    if previous != through:
        raise ValueError("Missing committed evidence")
    return info, sorted(segments)
