"""Regression checks for design-only research difficulty coverage."""
import copy
import json
import unittest

from lab.research_difficulty import ROOT, audit


class ResearchDifficultyTests(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads((ROOT / "lab/technology_catalog.json").read_text())
        self.proposal = json.loads((ROOT / "lab/research_difficulty_contract.json").read_text())

    def reject(self, change):
        proposal = copy.deepcopy(self.proposal)
        change(proposal)
        with self.assertRaises(ValueError):
            audit(self.catalog, proposal)

    def test_complete_catalog(self):
        result = audit(self.catalog, self.proposal)
        self.assertEqual(result["planned_technologies"], len(self.catalog["nodes"]))
        self.assertEqual(result["calibrated_technologies"], 0)
        self.assertEqual(result["runtime_changes"], 0)

    def test_missing_technology(self):
        self.reject(lambda p: p["technologies"].pop())

    def test_duplicate_technology(self):
        self.reject(lambda p: p["technologies"].append(p["technologies"][0]))

    def test_premature_calibration(self):
        self.reject(lambda p: p["technologies"][0].update(baseline_faces=700))

    def test_family_drift(self):
        self.reject(lambda p: p["technologies"][0].update(band="space"))

    def test_out_of_range(self):
        self.reject(lambda p: p["bands"].update(primitive=[500, 1000]))

    def test_increasing_envelope(self):
        self.reject(lambda p: p["bands"].update(space=[1, 30]))


if __name__ == "__main__":
    unittest.main()
