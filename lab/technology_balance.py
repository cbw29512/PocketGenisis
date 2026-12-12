"""Validate every catalog balance contract without granting runtime knowledge."""
import json
import logging
import re
from pathlib import Path
from lab.validate_technology_catalog import validate

ROOT = Path(__file__).resolve().parents[1]
LOG = logging.getLogger("technology-balance")


def read_statistics_sources(root=ROOT):
    paths = (
        root / "tools/lab_full_statistics_population.hpp",
        root / "tools/lab_full_statistics_capture_detail.hpp",
    )
    return "\\n".join(path.read_text() for path in paths)


def validate_balance(catalog, contract, statistics_source=None):
    if statistics_source is None:
        statistics_source = read_statistics_sources()
    # Existing readouts are context only, not verified technology attribution.
    # Capture every explicitly named YearRow field, including fields updated
    # through checked helper calls such as add(row.starvation, value).
    # Requiring a syntactic assignment here incorrectly rejects valid,
    # overflow-checked statistics producers.
    observed = set(re.findall(r"\brow\.(\w+)\b", statistics_source))
    validate(catalog)
    if contract.get("schema") != 1 or contract.get("kind") != "technology_balance_contract":
        raise ValueError("unsupported balance contract")
    nodes = {n["id"]: n for n in catalog["nodes"]}
    rows = contract["technologies"]
    entries = {r["id"]: r for r in rows}
    if len(rows) != len(entries) or set(entries) != set(nodes):
        raise ValueError("every catalog technology requires exactly one balance contract")
    ordinary = contract["policy"]["ordinary"]
    if (ordinary["max_level"], ordinary["benefit_bp_per_level"],
            ordinary["research_complexity_bp_per_level"]) != (5, 100, 50):
        raise ValueError("ordinary level policy changed")
    if contract["policy"]["ai"] != {"max_level": 100, "curve": "unqualified"}:
        raise ValueError("AI curve must remain separately unqualified")
    if not observed:
        raise ValueError("no authoritative year-stat producers found")
    missing_effect_bindings = 0
    for ident, row in entries.items():
        if row["requires"] != nodes[ident]["requires"]:
            raise ValueError(f"prerequisite contract drift: {ident}")
        if row["activation_evidence"] != nodes[ident]["evidence"]:
            raise ValueError(f"activation evidence drift: {ident}")
        for field in ("mechanic", "benefit", "penalty", "activation_evidence"):
            if not isinstance(row[field], str) or not row[field].strip():
                raise ValueError(f"missing causal {field}: {ident}")
        expected = ((100, "ai_curve_unqualified") if ident == "artificial_intelligence"
                    else (5, "ordinary_100bp_50bp"))
        if (row["max_level"], row["level_rule"]) != expected:
            raise ValueError(f"level policy drift: {ident}")
        measurements = row["measurements"]
        if set(measurements) != {"benefit", "penalty"}:
            raise ValueError(f"both effect measurements required: {ident}")
        for direction, measurement in measurements.items():
            if set(measurement) != {"binding", "context_columns"}:
                raise ValueError(f"invalid measurement contract: {ident}/{direction}")
            columns = measurement["context_columns"]
            if (not isinstance(columns, list)
                    or any(not isinstance(c, str) or c not in observed for c in columns)
                    or len(columns) != len(set(columns))):
                raise ValueError(f"unknown authoritative context column: {ident}/{direction}")
            # An aggregate, name or zero is not a verified effect binding.
            if measurement["binding"] is not None:
                raise ValueError(f"effect binding requires runtime qualification: {ident}/{direction}")
            missing_effect_bindings += 1
        if row["status"] != "design_unqualified":
            raise ValueError(f"runtime evidence required for qualification: {ident}")
    return {"design_contracts": len(entries), "runtime_qualified": 0,
            "affected_mechanics": len({r["mechanic"] for r in rows}),
            "missing_effect_bindings": missing_effect_bindings}


def load_balance(root=ROOT):
    return validate_balance(json.loads((root / "lab/technology_catalog.json").read_text()),
                            json.loads((root / "lab/technology_balance_contract.json").read_text()),
                            read_statistics_sources(root))


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(load_balance(), indent=2))
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Technology balance contract rejected")
        raise SystemExit(1)
