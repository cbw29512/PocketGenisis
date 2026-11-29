"""Synthetic biography fixtures; no real world mutations."""
import csv
import tempfile
import unittest
from pathlib import Path
from pixel_biography import biography, YEAR


class BiographyTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)/"seed-42-natural.csv"

    def write(self, suffix, records):
        with self.path.with_suffix(suffix).open("w", newline="") as stream:
            csv.writer(stream).writerows(records)

    def fixture(self):
        self.write(".csv", [
            ["tick","status","accepted_seed","births","deaths","living"],
            [40*YEAR,"complete",42,3,1,4]])
        self.records = [
            ["tick","event","pixel_id","birth_tick","parent1","parent2","death_cause","STR"],
            [0,"sample",1,0,0,0,0,""],
            [0,"sample",2,0,0,0,0,""],
            [YEAR,"birth",3,YEAR,1,2,0,12],
            [2*YEAR,"birth",4,2*YEAR,1,2,0,14],
            [20*YEAR,"birth",5,20*YEAR,3,4,0,10],
            [30*YEAR,"death",3,YEAR,1,2,1,12],
            [40*YEAR,"sample",1,0,0,0,0,""],
            [40*YEAR,"sample",2,0,0,0,0,""],
            [40*YEAR,"sample",4,2*YEAR,1,2,0,14],
            [40*YEAR,"sample",5,20*YEAR,3,4,0,10]]
        self.write(".pixels.csv", self.records)
        self.write(".buildings.csv", [["tick","builder_id","event_kind"],[25*YEAR,3,2]])

    def test_deceased_history(self):
        self.fixture()
        result = biography(self.path,3)
        self.assertEqual(result["status"],"deceased")
        self.assertEqual(result["age_years"],29)
        self.assertEqual(result["parents"],[1,2])
        self.assertEqual(result["descendants"],[5])
        self.assertEqual(result["attributes"]["STR"],12)
        self.assertIsNone(result["attributes"]["DEX"])
        self.assertEqual(len(result["recorded_contributions"]["construction_events"]),1)
        self.assertIsNone(result["recorded_contributions"]["research_events"])

    def test_founder_and_living(self):
        self.fixture()
        result = biography(self.path,1)
        self.assertIsNone(result["attributes"])
        self.assertEqual(result["descendants"],[3,4,5])
        self.assertEqual(biography(self.path,5)["status"],"alive_at_last_tick")

    def test_missing_and_corrupt(self):
        self.fixture()
        with self.assertRaises(LookupError):
            biography(self.path,456)
        self.write(".pixels.csv",self.records[:-1])
        with self.assertRaises(ValueError):
            biography(self.path,3)

    def test_record_after_death_rejected(self):
        self.fixture()
        self.write(".pixels.csv",self.records+[[40*YEAR,"sample",3,YEAR,1,2,0,12]])
        with self.assertRaisesRegex(ValueError,"after death"):
            biography(self.path,3)


if __name__ == "__main__":
    unittest.main()
