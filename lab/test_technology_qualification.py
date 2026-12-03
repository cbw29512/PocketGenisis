"""Regression tests for the technology admission audit."""
import copy
import json
import unittest
from pathlib import Path

from lab.technology_qualification import audit, load_and_audit

ROOT = Path(__file__).resolve().parents[1]


class TechnologyQualificationTest(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads((ROOT / "lab/technology_catalog.json").read_text())
        self.manifest = json.loads((ROOT / "lab/technology_runtime_contract.json").read_text())
        self.source = (ROOT / "core/discovery.hpp").read_text()

    def test_all_catalog_entries_accounted_for(self):
        result = load_and_audit(ROOT)
        self.assertEqual(result["catalog_nodes"], len(self.catalog["nodes"]))
        self.assertEqual(len(result["catalog_coverage"]), result["catalog_nodes"])
        self.assertEqual(result["runtime_rules"], len(self.manifest["runtime"]))
        self.assertEqual(result["qualified"], 0)
        self.assertFalse(result["ready_for_calibration"])
        farming = next(r for r in result["runtime_reconciliation"] if r["runtime_id"] == "farming")
        self.assertIn("domesticated_crops", farming["design_only_prerequisites"])
        self.assertIn("food_storage", farming["runtime_only_prerequisites"])

    def test_missing_rule_and_changed_prerequisite_fail_closed(self):
        bad = copy.deepcopy(self.manifest)
        bad["runtime"].pop()
        with self.assertRaisesRegex(ValueError, "coverage changed"):
            audit(self.catalog, bad, self.source)
        bad = copy.deepcopy(self.manifest)
        bad["runtime"][2]["requires"] = []
        with self.assertRaisesRegex(ValueError, "prerequisites changed"):
            audit(self.catalog, bad, self.source)

    def test_no_status_only_promotion(self):
        bad = copy.deepcopy(self.manifest)
        bad["runtime"][0]["status"] = "qualified"
        with self.assertRaisesRegex(ValueError, "implemented evidence gate"):
            audit(self.catalog, bad, self.source)
        bad = copy.deepcopy(self.manifest)
        bad["runtime"][0]["qualification"]["operational_test"] = "unverified"
        with self.assertRaisesRegex(ValueError, "unverified qualification evidence"):
            audit(self.catalog, bad, self.source)
