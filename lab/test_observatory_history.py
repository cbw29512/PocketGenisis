"""Historical queries must preserve exact evidence and avoid causal invention."""
import csv
import tempfile
import unittest
from pathlib import Path

from observatory_evidence import directory, DEATH_CAUSES
from observatory_history import interval, lifetime

FIELDS = ("tick", "event", "pixel_id", "name_v1", "namesake_parent_id",
          "parent1", "parent2", "birth_tick", "x", "y", "death_cause")


class HistoryTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "pixels.csv"
        self.records = [
            (10, "death", 3, "A #3", 0, 1, 2, 5, 0, 0, 5),
            (20, "death", 4, "B #4", 0, 1, 2, 20, 0, 0, 4),
            (30, "sample", 1, "Founder #1", 0, 0, 0, 0, 0, 0, 0),
            (30, "sample", 2, "Founder #2", 0, 0, 0, 0, 0, 0, 0),
            (30, "sample", 5, "C #5", 0, 1, 2, 25, 1, 1, 0),
        ]
        self.world = dict.fromkeys(DEATH_CAUSES.values(), 0)
        self.world.update(living=3, births=3, deaths=2, disease=1, childbirth=1)

    def people(self):
        with self.path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(FIELDS)
            writer.writerows(self.records)
        return directory(self.path, 30, self.world)

    def snapshot(self):
        return {"manifest": {"world_id": "test-world", "tick": 30},
                "pixels": sorted(self.people().values(), key=lambda p: int(p["pixel_id"])),
                "hall_of_fame": [], "building_events": []}

    def test_lifetime(self):
        result = lifetime(self.snapshot(), 3)
        self.assertEqual(result["death_cause_name"], "disease")
        self.assertEqual(result["age_ticks_at_death_or_snapshot"], 5)
        self.assertEqual(result["location_scope"], "last_recorded_location_only")
        self.assertEqual(lifetime(self.snapshot(), 1)["children"], ["3", "4", "5"])

    def test_unknown_pixel(self):
        with self.assertRaises(ValueError):
            lifetime(self.snapshot(), 645)

    def test_interval_is_not_disaster_attribution(self):
        result = interval(self.snapshot(), 5, 20)
        self.assertEqual(result["cohort_ids"], ["1", "2", "3"])
        self.assertEqual(result["survivor_ids"], ["1", "2"])
        self.assertEqual(result["deaths"], [
            {"pixel_id": "3", "death_tick": 10, "death_cause": "disease"}])
        self.assertEqual(result["new_identity_ids"], ["4"])
        self.assertIsNone(result["disaster_survivors"])
        self.assertIsNone(result["disaster_casualties"])

    def test_exact_end_of_tick_boundary(self):
        self.assertEqual(interval(self.snapshot(), 10, 10)["cohort_ids"], ["1", "2"])
        self.assertEqual(interval(self.snapshot(), 25, 30)["survivor_ids"], ["1", "2", "5"])
        for start, end in ((-1, 1), (20, 10), (0, 31)):
            with self.assertRaises(ValueError):
                interval(self.snapshot(), start, end)

    def test_wrong_death_totals(self):
        self.world.update(disease=0, starvation=1)
        with self.assertRaisesRegex(ValueError, "do not reconcile"):
            self.people()

    def test_unknown_death_cause(self):
        self.records[0] = (*self.records[0][:-1], 7)
        with self.assertRaisesRegex(ValueError, "Invalid Pixel death cause"):
            self.people()

    def test_living_record_cannot_have_death_cause(self):
        self.records[-1] = (*self.records[-1][:-1], 5)
        with self.assertRaisesRegex(ValueError, "Invalid Pixel death cause"):
            self.people()


if __name__ == "__main__":
    unittest.main()
