"""Focused invariants for the append-only building identity adapter."""
import csv
import tempfile
import unittest
from pathlib import Path
from observatory_building_events import EVENT_FIELDS, read_building_events
from observatory_buildings import building_history

class BuildingIdentityTest(unittest.TestCase):
    def test_site_slot_cannot_be_reused(self):
        with tempfile.TemporaryDirectory() as temporary:
            event_path = Path(temporary) / "world.buildings.csv"
            rows = [
                (100, "started", 100, "Shelter", 1, 64, 64, 0, 100, 0, 1, 0, 40, "building", "", ""),
                (200, "started", 200, "Campfire", 1, 65, 65, 0, 200, 0, 2, 0, 20, "building", "", ""),
            ]
            with event_path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow(EVENT_FIELDS)
                writer.writerows(rows)
            with self.assertRaisesRegex(ValueError, "Invalid building start transition"):
                building_history(event_path, Path("unused-samples.csv"),
                                 Path("unused-counts.csv"),
                                 "11111111-1111-4111-8111-111111111111", 300)

    def test_event_coordinates_must_match_tile(self):
        with tempfile.TemporaryDirectory() as temporary:
            event_path = Path(temporary) / "world.buildings.csv"
            rows = [
                (100, "started", 100, "Shelter", 1, 64, 0, 1, 100, 0, 1, 0, 40, "building", "", ""),
            ]
            with event_path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow(EVENT_FIELDS)
                writer.writerows(rows)
            with self.assertRaisesRegex(ValueError, "coordinates do not match tile"):
                read_building_events(event_path,
                                     "11111111-1111-4111-8111-111111111111", 300)

    def test_event_file_must_be_globally_chronological(self):
        with tempfile.TemporaryDirectory() as temporary:
            event_path = Path(temporary) / "world.buildings.csv"
            rows = [
                (100, "started", 100, "Shelter", 1, 64, 64, 0, 100, 0, 1, 0, 40, "building", "", ""),
                (150, "started", 150, "Campfire", 2, 65, 65, 0, 150, 0, 2, 0, 20, "building", "", ""),
                (200, "completed", 100, "Shelter", 1, 64, 64, 0, 100, 200, 1, 40, 40, "complete", "", ""),
                (175, "completed", 150, "Campfire", 2, 65, 65, 0, 150, 175, 2, 20, 20, "complete", "", ""),
            ]
            with event_path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow(EVENT_FIELDS)
                writer.writerows(rows)
            with self.assertRaisesRegex(ValueError, "Out-of-order evidence"):
                read_building_events(event_path,
                                     "11111111-1111-4111-8111-111111111111", 300)

if __name__ == "__main__":
    unittest.main()
