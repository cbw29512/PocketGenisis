"""Genesis-origin reader regression; no network or simulation mutation."""
import csv
import tempfile
import unittest
from pathlib import Path

from observatory_evidence import directory, hall_of_fame, DEATH_CAUSES
from observatory_history import lifetime
from test_observatory_history import FIELDS


class GenesisHistoryTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.path = Path(scratch.name) / "pixels.csv"
        self.hall = self.path.with_name("hall.csv")
        self.records = [(0, "creation", i, f"Pixel #{i}", 0, 1, 2, 0, 1, 1, 0, 3, 18)
                        for i in range(3, 23)]
        self.records += [(1, "death", 3, "Pixel #3", 0, 1, 2, 0, 1, 1, 2, 3, 18)]
        self.records += [(2, "sample", i, f"Pixel #{i}", 0, 0, 0, 0, 0, 0, 0, 0, 0)
                         for i in (1, 2)]
        self.records += [(2, "sample", i, f"Pixel #{i}", 0, 1, 2, 0, 1, 1, 0, 3, 18)
                         for i in range(4, 23)]
        self.world = dict.fromkeys(DEATH_CAUSES.values(), 0)
        self.world.update(created=20, genesis_count=1, living=21, deaths=1,
                          births=0, dehydration=1)

    def people(self):
        with self.path.open("w", newline="", encoding="utf-8") as out:
            writer = csv.writer(out)
            writer.writerow((*FIELDS, "genesis_generation_id", "initial_age_years"))
            writer.writerows(self.records)
        return directory(self.path, 2, self.world)

    def test_creation_and_biological_age(self):
        people = self.people()
        self.assertEqual(people["3"]["origin"], "founder_creation")
        snapshot = {"manifest": {"world_id": "test", "tick": 2},
                    "pixels": list(people.values()), "hall_of_fame": [], "building_events": []}
        self.assertEqual(lifetime(snapshot, 3)["age_ticks_at_death_or_snapshot"], 18*43200+1)
        with self.hall.open("w", newline="", encoding="utf-8") as out:
            writer = csv.writer(out)
            writer.writerow(("snapshot_tick", "category", "pixel_id", "name_v1",
                             "event_tick", "age_ticks", "achievement"))
            writer.writerow((2, "oldest_living_mortal", 4, "Pixel #4", 2, 18*43200+2, "Oldest"))
            writer.writerow((2, "longest_completed_lifespan", 3, "Pixel #3", 1, 18*43200+1, "Longest"))
        self.assertEqual(len(hall_of_fame(self.hall, 2, people, 0)), 2)

    def test_missing_creation_row(self):
        self.records.pop(1)
        with self.assertRaises(ValueError):
            self.people()

    def test_creation_not_birth(self):
        row = self.records[0]
        self.records[0] = (row[0], "birth", *row[2:])
        with self.assertRaises(ValueError):
            self.people()

    def test_wrong_generation_count(self):
        self.world["genesis_count"] = 2
        with self.assertRaises(ValueError):
            self.people()


if __name__ == "__main__":
    unittest.main()
