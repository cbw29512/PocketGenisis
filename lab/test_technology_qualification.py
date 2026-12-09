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


class MilitaryRoleDesignTest(unittest.TestCase):
    def test_roles_reference_balanced_planned_capabilities(self):
        catalog = json.loads((ROOT / "lab/technology_catalog.json").read_text())
        balance = json.loads((ROOT / "lab/technology_balance_contract.json").read_text())
        registry = json.loads((ROOT / "lab/military_role_contract.json").read_text())
        nodes = {row["id"]: row for row in catalog["nodes"]}
        costs = {row["id"]: row for row in balance["technologies"]}
        self.assertEqual(registry["kind"], "military_role_design")
        roles = {row["id"]: row for row in registry["roles"]}
        self.assertEqual(len(roles), len(registry["roles"]))
        self.assertTrue({"warrior", "infantry", "armored_knight", "cavalry",
                         "machine_gunner", "vehicle_crew"} <= roles.keys())
        for role in roles.values():
            with self.subTest(role=role["id"]):
                self.assertEqual(role["status"], "planned")
                self.assertEqual(role["rank_system"], "regulated_service")
                self.assertEqual(role["labor"], "exclusive_duty_allocation")
                self.assertTrue(role["assets"] and role["requires"])
                self.assertTrue(role["benefit"] and role["penalty"])
                for dependency in role["requires"]:
                    self.assertEqual(nodes[dependency]["status"], "planned")
                    self.assertTrue(costs[dependency]["penalty"])
                    self.assertEqual(costs[dependency]["status"], "design_unqualified")
        self.assertIn("suitable_trained_mount", roles["cavalry"]["assets"])
        self.assertIn("usable_armor", roles["armored_knight"]["assets"])
        self.assertIn("consumable_supply", roles["machine_gunner"]["assets"])
        self.assertIn("operating_energy", roles["vehicle_crew"]["assets"])



class MilitaryEquipmentContractTest(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads((ROOT / "lab/technology_catalog.json").read_text())
        self.registry = json.loads((ROOT / "lab/military_role_contract.json").read_text())

    def test_local_qualification_does_not_skip_transitive_dependencies(self):
        from lab.military_equipment_contract import validate_equipment, missing_production_capabilities
        profiles = validate_equipment(self.catalog, self.registry)
        self.assertEqual(len(profiles), 8)
        self.assertIn("military_equipment", missing_production_capabilities(
            self.catalog, self.registry, "primitive_equipment", set()))
        self.assertIn("precision_tools", missing_production_capabilities(
            self.catalog, self.registry, "industrial_equipment", {"industrial_military_equipment"}))
        self.assertIn("motor_transport", missing_production_capabilities(
            self.catalog, self.registry, "mechanized_equipment", {"mechanized_service"}))
        self.assertFalse(missing_production_capabilities(
            self.catalog, self.registry, "primitive_equipment",
            {node["id"] for node in self.catalog["nodes"]}))

    def test_invalid_asset_and_unverified_admission_rejected(self):
        from lab.military_equipment_contract import validate_equipment
        policy = self.registry["equipment_policy"]
        policy["profiles"][0]["asset"] = "imaginary_asset"
        with self.assertRaises(ValueError):
            validate_equipment(self.catalog, self.registry)
        policy["profiles"][0]["asset"] = "usable_equipment"
        policy["admission"].remove("paid_manufacturing_labor")
        with self.assertRaises(ValueError):
            validate_equipment(self.catalog, self.registry)


    def test_equipment_gaps_use_audited_runtime_not_design_names(self):
        report = load_and_audit()
        gaps = {row["profile"]: row for row in report["military_production_gaps"]}
        self.assertEqual(set(gaps["primitive_equipment"]["missing_runtime_rules"]),
                         {"hafting", "military_equipment"})
        self.assertEqual(set(gaps["protective_equipment"]["missing_runtime_rules"]),
                         {"protective_armor"})
        self.assertIn("hide_processing", gaps["protective_equipment"]["mapped_unqualified"])
        self.assertTrue(all(not row["qualified_local_production"]
                            and not row["equipment_admitted"] for row in gaps.values()))
        from lab.military_equipment_contract import production_gap_report, missing_production_capabilities
        report["qualified"] = 1
        with self.assertRaises(ValueError):
            production_gap_report(self.catalog, self.registry, report)
        with self.assertRaises(ValueError):
            missing_production_capabilities(self.catalog, self.registry,
                                            "primitive_equipment", {"imaginary_technology"})
