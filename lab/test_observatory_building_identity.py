"""Focused invariants for the append-only building identity adapter."""
import csv
import tempfile
import unittest
from pathlib import Path
from observatory_building_events import EVENT_FIELDS
from observatory_buildings import building_history

class BuildingIdentityTest(unittest.TestCase):
    def test_site_slot_cannot_be_reused(self):
        with tempfile.TemporaryDirectory() as temporary:
            event_path = Path(temporary) / "world.buildings.csv"
            rows = [
                (100, "started", 100, "Shelter", 1, 64, 0, 1, 100, 0, 1, 0, 40, "building", "", ""),
                (200, "started", 200, "Campfire", 1, 65, 1, 1, 200, 0, 2, 0, 20, "building", "", ""),
            ]
            with event_path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow(EVENT_FIELDS)
                writer.writerows(rows)
            with self.assertRaisesRegex(ValueError, "Invalid building start transition"):
                building_history(event_path, Path("unused-samples.csv"),
                                 Path("unused-counts.csv"),
                                 "11111111-1111-4111-8111-111111111111", 300)

if __name__ == "__main__":
    unittest.main()
