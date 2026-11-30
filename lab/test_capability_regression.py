"""Exhaustive single-loss graph fixtures; not live historical evidence."""
import json
import unittest
from validate_technology_catalog import validate
from pathlib import Path
from capability_regression import CapabilityGraph, LocalState


class RegressionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        catalog = json.loads(Path(__file__).with_name("technology_catalog.json").read_text())
        cls.graph = CapabilityGraph(catalog)
        cls.full = LocalState(cls.graph.ids, cls.graph.ids)

    def test_every_single_loss_and_rebuild(self):
        g = self.graph
        for key in sorted(g.ids):
            with self.subTest(key=key):
                expected = {key}
                # Independent closure oracle, no topological-order dependence.
                while True:
                    extra = {k for k, req in g.requires.items() if req & expected}
                    if extra <= expected:
                        break
                    expected |= extra
                damaged, lost = g.invalidate(self.full, lost_knowledge=[key])
                self.assertEqual(lost, expected)
                self.assertEqual(damaged.known, g.ids - {key})
                self.assertEqual(damaged.qualified, g.ids - expected)
                relearned = g.learn(damaged, key)
                self.assertEqual(relearned.qualified, damaged.qualified)
                rebuilt = g.demonstrate(relearned, key)
                self.assertEqual(rebuilt.qualified, damaged.qualified | {key})
                for dep in g.order:
                    if dep in expected and dep != key:
                        rebuilt = g.demonstrate(rebuilt, dep)
                self.assertEqual(rebuilt, self.full)

    def test_failure_without_knowledge_erasure(self):
        g = self.graph
        damaged, lost = g.invalidate(self.full, failed_capabilities=["smelting"])
        self.assertEqual(damaged.known, self.full.known)
        self.assertTrue({"smelting", "iron", "steel", "precision_tools",
                         "crewed_spaceflight"} <= lost)
        self.assertIn("oral_teaching", damaged.qualified)
        with self.assertRaisesRegex(ValueError, "prerequisites"):
            g.demonstrate(damaged, "steel")
        rebuilt = g.demonstrate(damaged, "smelting")
        self.assertNotIn("iron", rebuilt.qualified)
        self.assertNotIn("crewed_spaceflight", rebuilt.qualified)

    def test_local_knowledge_and_qualification_distinct(self):
        g = self.graph
        damaged, _ = g.invalidate(self.full, lost_knowledge=["fire"])
        with self.assertRaisesRegex(ValueError, "knowledge"):
            g.demonstrate(damaged, "fire")
        self.assertNotIn("fire", damaged.known)
        self.assertIn("cooking", damaged.known)
        self.assertNotIn("cooking", damaged.qualified)
        # Other isolated society retains its own independent state.
        self.assertIn("fire", self.full.qualified)

    def test_multiple_losses_and_invalid_inputs(self):
        g = self.graph
        damaged, _ = g.invalidate(self.full, lost_knowledge=["fire", "stone_tools"])
        self.assertNotIn("cooking", damaged.qualified)
        self.assertNotIn("farming", damaged.qualified)
        with self.assertRaises(ValueError):
            g.invalidate(self.full, lost_knowledge=["not_a_technology"])
        with self.assertRaises(ValueError):
            g.check(LocalState(g.ids, frozenset({"crewed_spaceflight"})))


def fixture_node(key, required=(), alternatives=None):
    node = {"id": key, "name": key, "family": "primitive", "domain": "test",
            "requires": list(required), "evidence": "Synthetic graph fixture",
            "status": "planned"}
    if alternatives is not None:
        node["requires_any"] = alternatives
    return node


def fixture_catalog(nodes, schema=2):
    return {"schema": schema, "kind": "design_only", "nodes": nodes}


class AlternativeRouteTests(unittest.TestCase):
    def setUp(self):
        # Two complete routes, both requiring local craft knowledge.
        # This is a graph fixture, not a qualified manufacturing recipe.
        self.data = fixture_catalog([
            fixture_node("craft"), fixture_node("fiber"),
            fixture_node("clay"), fixture_node("kiln"),
            fixture_node("container", ["craft"], [["fiber"], ["clay", "kiln"]]),
            fixture_node("storage", ["container"]),
        ])
        self.graph = CapabilityGraph(self.data)
        self.full = LocalState(self.graph.ids, self.graph.ids)

    def test_alternative_survives_and_common_requirement_blocks(self):
        g = self.graph
        damaged, lost = g.invalidate(self.full, failed_capabilities=["fiber"])
        self.assertEqual(lost, {"fiber"})
        self.assertIn("storage", damaged.qualified)
        damaged, lost = g.invalidate(damaged, failed_capabilities=["kiln"])
        self.assertEqual(lost, {"kiln", "container", "storage"})
        self.assertEqual(damaged.known, self.full.known)
        _, lost = g.invalidate(self.full, lost_knowledge=["craft"])
        self.assertEqual(lost, {"craft", "container", "storage"})

    def test_restore_route_does_not_automatically_restore_dependents(self):
        g = self.graph
        damaged, _ = g.invalidate(self.full, lost_knowledge=["fiber", "kiln"])
        with self.assertRaisesRegex(ValueError, "prerequisites"):
            g.demonstrate(damaged, "container")
        learned = g.learn(damaged, "kiln")
        self.assertEqual(learned.qualified, damaged.qualified)
        restored = g.demonstrate(learned, "kiln")
        self.assertNotIn("container", restored.qualified)
        restored = g.demonstrate(restored, "container")
        self.assertNotIn("storage", restored.qualified)
        self.assertIn("storage", g.demonstrate(restored, "storage").qualified)

    def test_invalid_routes_are_rejected(self):
        for alternatives in ([], [[]], [["missing"]], [["fiber"], ["fiber"]],
                             [["craft"]], [["storage"]], ["fiber"]):
            with self.subTest(alternatives=alternatives):
                data = fixture_catalog(self.data["nodes"][:-2] + [
                    fixture_node("container", ["craft"], alternatives),
                    fixture_node("storage", ["container"])])
                with self.assertRaises(ValueError):
                    validate(data)
        with self.assertRaises(ValueError):
            validate(fixture_catalog(self.data["nodes"], schema=1))

    def test_catalog_row_order_does_not_change_graph(self):
        other = CapabilityGraph(fixture_catalog(list(reversed(self.data["nodes"]))))
        self.assertEqual(other.order, self.graph.order)
        self.assertEqual(other.groups, self.graph.groups)

    def test_thousands_of_nodes_without_recursive_depth_limit(self):
        count = 3600
        nodes = [fixture_node(f"tech_{i}", [f"tech_{i-1}"] if i else [])
                 for i in range(count)]
        data = fixture_catalog(nodes)
        self.assertEqual(validate(data)["max_dependency_depth"], count)
        g = CapabilityGraph(data)
        full = LocalState(g.ids, g.ids)
        damaged, lost = g.invalidate(full, failed_capabilities=["tech_0"])
        self.assertEqual(len(lost), count)
        self.assertFalse(damaged.qualified)
        self.assertEqual(damaged.known, g.ids)


if __name__ == "__main__":
    unittest.main()
