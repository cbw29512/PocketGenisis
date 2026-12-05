"""Validate research difficulty proposals without activating engine mechanics."""
import json
import logging
from pathlib import Path

from lab.validate_technology_catalog import FAMILIES, validate

ROOT = Path(__file__).resolve().parents[1]
LOG = logging.getLogger(__name__)


def audit(catalog, proposal):
    """Require complete explicit coverage; reject premature runtime admission."""
    validate(catalog)
    if (proposal.get("schema"), proposal.get("kind"), proposal.get("status"),
            proposal.get("units")) != (
            1, "research_difficulty_proposal", "design_unqualified",
            "successful_faces_per_d1000"):
        raise ValueError("unsupported research difficulty proposal")
    bands = proposal["bands"]
    if set(bands) != set(FAMILIES):
        raise ValueError("research difficulty family coverage changed")
    previous = (999, 999)
    for family in FAMILIES:
        bounds = bands[family]
        if (not isinstance(bounds, list) or len(bounds) != 2
                or any(type(value) is not int for value in bounds)
                or not 1 <= bounds[0] <= bounds[1] <= 999):
            raise ValueError(f"invalid d1000 interval: {family}")
        # Declining family envelopes are design guidance, not an era gate.
        if bounds[0] > previous[0] or bounds[1] > previous[1]:
            raise ValueError(f"family difficulty envelope increases: {family}")
        previous = bounds
    nodes = {node["id"]: node for node in catalog["nodes"]}
    entries = {}
    for row in proposal["technologies"]:
        ident = row["id"]
        if ident not in nodes or ident in entries:
            raise ValueError(f"unknown or duplicate technology: {ident}")
        if (row["band"] != nodes[ident]["family"]
                or row["baseline_faces"] is not None
                or row["status"] != "unqualified"):
            raise ValueError(f"unqualified difficulty or family drift: {ident}")
        entries[ident] = row
    if set(entries) != set(nodes):
        raise ValueError("every technology requires an explicit proposal row")
    return {
        "planned_technologies": len(entries),
        "family_intervals": bands,
        "calibrated_technologies": 0,
        "runtime_changes": 0,
    }


def load(root=ROOT):
    return audit(
        json.loads((root / "lab/technology_catalog.json").read_text()),
        json.loads((root / "lab/research_difficulty_contract.json").read_text()),
    )


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(load(), indent=2))
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Research difficulty proposal rejected")
        raise SystemExit(1)
