"""Validate planned technology dependencies; never grant runtime knowledge."""
import json
import logging
import re
from pathlib import Path

FAMILIES = ("primitive", "forager", "cultivation", "settlement", "metals",
            "organized", "industrial", "electrical", "information", "space")
LOG = logging.getLogger("technology-catalog")


def validate(data):
    if data.get("schema") != 1 or data.get("kind") != "design_only":
        raise ValueError("unsupported design catalog")
    nodes = {}
    for node in data["nodes"]:
        ident = node["id"]
        if not re.fullmatch(r"[a-z][a-z0-9_]*", ident) or ident in nodes:
            raise ValueError(f"invalid or duplicate ID: {ident}")
        if node["family"] not in FAMILIES or node["status"] != "planned":
            raise ValueError(f"invalid family or runtime status: {ident}")
        if not all(isinstance(node[k], str) and node[k].strip()
                   for k in ("name", "domain", "evidence")):
            raise ValueError(f"missing functional evidence: {ident}")
        req = node["requires"]
        if not isinstance(req, list) or len(req) != len(set(req)):
            raise ValueError(f"invalid prerequisites: {ident}")
        nodes[ident] = node
    for ident, node in nodes.items():
        for req in node["requires"]:
            if req not in nodes:
                raise ValueError(f"unknown dependency: {ident} -> {req}")
    depth = {}
    visiting = set()

    def visit(ident):
        if ident in visiting:
            raise ValueError(f"dependency cycle at {ident}")
        if ident not in depth:
            visiting.add(ident)
            depth[ident] = 1 + max((visit(req) for req in nodes[ident]["requires"]), default=0)
            visiting.remove(ident)
        return depth[ident]

    for ident in nodes:
        visit(ident)
    return {"nodes": len(nodes),
            "families": {family: sum(n["family"] == family for n in nodes.values())
                         for family in FAMILIES},
            "max_dependency_depth": max(depth.values(), default=0),
            "runtime_enabled": 0}


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        path = Path(__file__).with_name("technology_catalog.json")
        print(json.dumps(validate(json.loads(path.read_text())), indent=2))
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Technology catalog rejected")
        raise SystemExit(1)
