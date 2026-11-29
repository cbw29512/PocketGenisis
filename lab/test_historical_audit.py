"""Synthetic evidence fixtures, not claims about real historical demography."""
import csv
import tempfile
import unittest
from pathlib import Path
from historical_audit import audit_world, YEAR


class AuditTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)/"seed-0-natural.csv"

    def write(self, path, rows):
        with path.open("w", newline="") as f:
            writer = csv.writer(f)
            writer.writerows(rows)

    def fixture(self):
        self.write(self.path, [
            ["tick","status","accepted_seed","births","deaths","living",
             "under2_deaths","starvation","dehydration","old_age","childbirth","disease","parental_childbirth"],
            [20*YEAR,"complete",42,4,2,4,2,1,0,0,1,0,0]])
        self.write(self.path.with_suffix(".services.csv"), [
            ["tick","crop_harvests"],[0,0],[YEAR,0],[2*YEAR,1],[20*YEAR,5]])
        self.events = [
            ["tick","event","pixel_id","birth_tick","death_cause"],
            [0,"sample",1,0,0],
            [YEAR,"birth",3,YEAR,0],
            [YEAR,"death",4,YEAR,4],
            [YEAR+1,"death",3,YEAR,1],
            [2*YEAR,"birth",5,2*YEAR,0],
            [19*YEAR,"birth",6,19*YEAR,0]]
        self.write(self.path.with_suffix(".pixels.csv"), self.events)

    def test_censoring_and_founders(self):
        self.fixture()
        result = audit_world(self.path)
        self.assertEqual(result["first_harvest_sample_interval"],[YEAR,2*YEAR])
        self.assertEqual(result["historical_stage"],"unqualified")
        self.assertEqual(result["deliveries"],4)
        self.assertEqual(result["live_births_recorded"],3)
        self.assertEqual(result["fatal_deliveries_ambiguous"],1)
        self.assertEqual(result["living_mortals"],2)
        self.assertEqual(result["cohorts"]["1"]["eligible"],3)
        self.assertEqual(result["cohorts"]["2"],{"eligible":2,"deaths":1,"survival_pct":50.0})
        self.assertEqual(result["cohorts"]["18"]["eligible"],2)
        self.assertAlmostEqual(result["person_years"],19.0,places=3)

    def test_missing_event_rejected(self):
        self.fixture()
        self.write(self.path.with_suffix(".pixels.csv"),self.events[:-1])
        with self.assertRaisesRegex(ValueError,"reconciliation"):
            audit_world(self.path)

    def test_duplicate_rejected(self):
        self.fixture()
        self.write(self.path.with_suffix(".pixels.csv"),self.events+[self.events[2]])
        with self.assertRaisesRegex(ValueError,"duplicate"):
            audit_world(self.path)


if __name__ == "__main__":
    unittest.main()
