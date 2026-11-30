"""Validate versioned planned technology dependencies; never grant runtime knowledge."""
import heapq
import json
import logging
import re
from pathlib import Path

FAMILIES = ("primitive", "forager", "cultivation", "settlement", "metals",
            "organized", "industrial", "electrical", "information", "space")
LOG = logging.getLogger("technology-catalog")


def _ids(values, ident):
    if (not isinstance(values, list)
            or any(not isinstance(v, str) for v in values)
            or len(values) != len(set(values))):
        raise ValueError(f"invalid prerequisites: {ident}")
    return frozenset(values)


def prerequisite_groups(node, schema):
    """Common requirements AND at least one complete alternative group.

    V1 has one mandatory group. V2 can add nonempty alternative groups.
    No empty alternative can silently bypass a physical prerequisite.
    """
    common = _ids(node["requires"], node["id"])
    if "requires_any" not in node:
        return (common,)
    if schema != 2:
        raise ValueError("alternative prerequisites require schema 2")
    alternatives = node["requires_any"]
    if not isinstance(alternatives, list) or not alternatives:
        raise ValueError(f"missing alternatives: {node['id']}")
    groups = []
    for alternative in alternatives:
        route = _ids(alternative, node["id"])
        if not route or route & common:
            raise ValueError(f"empty or redundant alternative: {node['id']}")
        groups.append(common | route)
    if len(groups) != len(set(groups)):
        raise ValueError(f"duplicate alternatives: {node['id']}")
    return tuple(groups)


def topological_order(groups):
    """Conservative DAG: even optional edges must not form cycles.

    Heap ordering makes iteration deterministic; iterative processing
    avoids recursion limits when the catalog grows to thousands of entries.
    """
    dependencies = {key: frozenset().union(*routes)
                    for key, routes in groups.items()}
    reverse = {key: [] for key in dependencies}
    counts = {}
    for key, required in dependencies.items():
        counts[key] = len(required)
        for dependency in required:
            if dependency not in reverse:
                raise ValueError(f"unknown dependency: {key} -> {dependency}")
            reverse[dependency].append(key)
    ready = [key for key, count in counts.items() if not count]
    heapq.heapify(ready)
    order = []
    depth = {}
    while ready:
        key = heapq.heappop(ready)
        order.append(key)
        depth[key] = 1 + max((depth[d] for d in dependencies[key]), default=0)
        for dependent in reverse[key]:
            counts[dependent] -= 1
            if not counts[dependent]:
                heapq.heappush(ready, dependent)
    if len(order) != len(dependencies):
        raise ValueError("dependency cycle in catalog (including alternatives)")
    return tuple(order), depth


def validate(data):
    schema = data.get("schema")
    if type(schema) is not int or schema not in (1, 2) or data.get("kind") != "design_only":
        raise ValueError("unsupported design catalog")
    nodes = {}
    groups = {}
    for node in data["nodes"]:
        ident = node["id"]
        if not isinstance(ident, str) or not re.fullmatch(r"[a-z][a-z0-9_]*", ident) or ident in nodes:
            raise ValueError(f"invalid or duplicate ID: {ident}")
        if node["family"] not in FAMILIES or node["status"] != "planned":
            raise ValueError(f"invalid family or runtime status: {ident}")
        if not all(isinstance(node[k], str) and node[k].strip()
                   for k in ("name", "domain", "evidence")):
            raise ValueError(f"missing functional evidence: {ident}")
        groups[ident] = prerequisite_groups(node, schema)
        nodes[ident] = node
    _, depth = topological_order(groups)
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
