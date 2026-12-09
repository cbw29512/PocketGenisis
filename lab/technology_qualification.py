"""Fail-closed reconciliation of the planned graph and actual discovery rules."""
import json
import logging
import re
from pathlib import Path

from lab.validate_technology_catalog import validate

LOG = logging.getLogger("technology-qualification")
ROOT = Path(__file__).resolve().parents[1]


def audit(catalog, manifest, source):
    """Report coverage, dependency mismatches and missing qualification evidence.

    Read actual C++ rule rows rather than counting design IDs as discoveries.
    This gate does not tune coefficients or authorize any simulated action.
    """
    validate(catalog)
    if manifest.get("schema") != 1 or manifest.get("kind") != "runtime_reconciliation":
        raise ValueError("unsupported runtime reconciliation")
    nodes = {node["id"]: node for node in catalog["nodes"]}
    # The legacy rule table has one literal name and prerequisite expression
    # per row, including all optional full-engine technologies.
    table = source.split("rules{{", 1)[1].split("}};", 1)[0]
    actual = {}
    for name, expr in re.findall(r'\{"([^"]+)",([^,]+),', table):
        if name in actual:
            raise ValueError(f"duplicate runtime rule: {name}")
        dependencies = re.findall(r"tech_bit\((\w+)\)", expr)
        if not dependencies and expr.strip() != "0":
            raise ValueError(f"unrecognized runtime prerequisite: {name}")
        actual[name] = sorted(dependencies)
    if not actual:
        raise ValueError("no runtime rule rows found")
    rows = manifest["runtime"]
    by_id = {row["id"]: row for row in rows}
    if len(by_id) != len(rows) or len({row["name"] for row in rows}) != len(rows):
        raise ValueError("duplicate runtime technology")
    if set(actual) != {row["name"] for row in rows}:
        raise ValueError("runtime rule coverage changed; reconcile before admission")
    mapped = {}
    runtime_report = []
    for row in rows:
        ident = row["id"]
        target = row["catalog_id"]
        if target not in nodes or target in mapped:
            raise ValueError(f"invalid or duplicate catalog mapping: {ident}")
        if sorted(row["requires"]) != actual[row["name"]]:
            raise ValueError(f"runtime prerequisites changed: {ident}")
        if any(dep not in by_id for dep in row["requires"]):
            raise ValueError(f"unknown runtime prerequisite: {ident}")
        if not all(isinstance(row[key], str) and row[key].strip()
                   for key in ("activation", "metric", "counterweight")):
            raise ValueError(f"missing causal contract: {ident}")
        # Until an evidence-backed admission mechanism exists, reject any
        # attempt to promote a manifest entry by editing a status string.
        if row["status"] != "unqualified" or row["benefit_status"] != "unwired":
            raise ValueError(f"qualification requires implemented evidence gate: {ident}")
        proof = row["qualification"]
        if set(proof) != {"operational_test", "loss_recovery_test", "matched_seed_evidence"}:
            raise ValueError(f"incomplete evidence schema: {ident}")
        if any(value is not None for value in proof.values()):
            raise ValueError(f"unverified qualification evidence: {ident}")
        mapped[target] = ident
        actual_catalog_deps = {by_id[dep]["catalog_id"] for dep in row["requires"]}
        design_deps = set(nodes[target]["requires"])
        runtime_report.append({
            "runtime_id": ident, "catalog_id": target,
            "runtime_only_prerequisites": sorted(actual_catalog_deps - design_deps),
            "design_only_prerequisites": sorted(design_deps - actual_catalog_deps),
            "identity_reconciliation_required": ident != target,
            "benefit_status": row["benefit_status"],
            "qualified": False,
        })
    return {
        "catalog_nodes": len(nodes), "runtime_rules": len(actual),
        "qualified": 0, "unwired_benefits": len(rows),
        "catalog_coverage": [
            {"id": ident, "status": "mapped_unqualified" if ident in mapped else "not_implemented"}
            for ident in sorted(nodes)
        ],
        "runtime_reconciliation": runtime_report,
        "ready_for_calibration": False,
    }


def load_and_audit(root=ROOT):
    from lab.military_equipment_contract import production_gap_report

    catalog = json.loads((root / "lab/technology_catalog.json").read_text())
    report = audit(catalog,
                   json.loads((root / "lab/technology_runtime_contract.json").read_text()),
                   (root / "core/discovery.hpp").read_text())
    registry = json.loads((root / "lab/military_role_contract.json").read_text())
    report["military_production_gaps"] = production_gap_report(catalog, registry, report)
    return report


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(load_and_audit(), indent=2))
    except (OSError, KeyError, IndexError, TypeError, ValueError):
        LOG.exception("Technology qualification rejected")
        raise SystemExit(1)
