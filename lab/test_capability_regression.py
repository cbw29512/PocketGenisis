"""Exhaustive single-loss graph fixtures; not live historical evidence."""
import json
import unittest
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


if __name__ == "__main__":
    unittest.main()
