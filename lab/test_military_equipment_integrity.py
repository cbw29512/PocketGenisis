"""D05 equipment contract regression: reuse canonical technology graph safety."""

import copy
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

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
    def test_malformed_technology_graph_never_qualifies_equipment(self):
        # A malformed dependency graph may not be interpreted as an
        # already-qualified inventory source, even if the caller claims
        # every listed capability is available.
        from lab.military_equipment_contract import validate_equipment
        for change, expected in (
            ("cycle", "dependency cycle"),
            ("missing", "unknown dependency"),
            ("duplicate", "duplicate ID"),
            ("status", "invalid family or runtime status"),
        ):
            with self.subTest(change=change):
                graph = copy.deepcopy(self.catalog)
                if change == "cycle":
                    graph["nodes"][0]["requires"] = [graph["nodes"][0]["id"]]
                elif change == "missing":
                    graph["nodes"][0]["requires"] = ["not_a_capability"]
                elif change == "duplicate":
                    graph["nodes"].append(copy.deepcopy(graph["nodes"][0]))
                else:
                    graph["nodes"][0]["status"] = "qualified"
                with self.assertRaisesRegex(ValueError, expected):
                    validate_equipment(graph, self.registry)
