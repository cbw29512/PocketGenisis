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


class TechnologyBalanceTest(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads((ROOT / "lab/technology_catalog.json").read_text())
        self.contract = json.loads((ROOT / "lab/technology_balance_contract.json").read_text())

    def test_full_coverage(self):
        from lab.technology_balance import validate_balance
        result = validate_balance(self.catalog, self.contract)
        self.assertEqual(result["design_contracts"], len(self.catalog["nodes"]))
        self.assertEqual(result["runtime_qualified"], 0)
        self.assertEqual(result["missing_effect_bindings"], 2 * len(self.catalog["nodes"]))

    def test_missing_cost_or_dependency_fails(self):
        from lab.technology_balance import validate_balance
        for field, value, message in (
            ("penalty", "", "missing causal penalty"),
            ("requires", ["fire"], "prerequisite contract drift"),
            ("status", "balanced", "runtime evidence required"),
            ("max_level", 100, "level policy drift"),
        ):
            with self.subTest(field=field):
                bad = copy.deepcopy(self.contract)
                bad["technologies"][0][field] = value
                with self.assertRaisesRegex(ValueError, message):
                    validate_balance(self.catalog, bad)
        bad = copy.deepcopy(self.contract)
        bad["technologies"].pop()
        with self.assertRaisesRegex(ValueError, "exactly one balance contract"):
            validate_balance(self.catalog, bad)

    def test_effects_cannot_use_invented_or_unattributed_stats(self):
        from lab.technology_balance import validate_balance
        for direction in ("benefit", "penalty"):
            with self.subTest(direction=direction):
                bad = copy.deepcopy(self.contract)
                bad["technologies"][0]["measurements"][direction]["context_columns"] = ["fictional_stat"]
                with self.assertRaisesRegex(ValueError, "unknown authoritative context column"):
                    validate_balance(self.catalog, bad)
                for binding in (0, "ecology_food"):
                    bad = copy.deepcopy(self.contract)
                    bad["technologies"][0]["measurements"][direction]["binding"] = binding
                    with self.assertRaisesRegex(ValueError, "effect binding requires runtime qualification"):
                        validate_balance(self.catalog, bad)
        bad = copy.deepcopy(self.contract)
        del bad["technologies"][0]["measurements"]["penalty"]
        with self.assertRaisesRegex(ValueError, "both effect measurements required"):
            validate_balance(self.catalog, bad)
