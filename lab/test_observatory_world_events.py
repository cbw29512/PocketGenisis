"""Event chronology may never transform a selected proposal into a disaster."""
import csv
import tempfile
import unittest
from pathlib import Path

from observatory_world_events import LEGACY, SPECTRUM, read_world_events
from observatory_history import annual_event


class WorldEventHistoryTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "world.world-events.csv"

    def write(self, header, records):
        with self.path.open("w", encoding="utf-8", newline="") as out:
            writer = csv.writer(out)
            writer.writerow(header)
            writer.writerows(records)

    def read(self, tick=43200):
        return read_world_events(self.path, "test-world", tick, 43200)

    def test_missing_and_empty_are_distinct(self):
        self.assertIsNone(self.read(0))
        self.write(LEGACY, [])
        self.assertEqual(self.read(0), [])
        with self.assertRaises(ValueError):
            self.read()

    def test_disabled_flood_is_not_a_disaster(self):
        self.write(LEGACY, [(1, 100, "normal", 800, 1000, "Life Goes On",
                            "flooding", 0, 0, 0)])
        event = self.read()[0]
        self.assertEqual(event["selected_candidate"], "flooding")
        self.assertEqual(event["effective_event"], "normal")
        self.assertEqual(event["status"], "disabled_candidate")
        self.assertIsNone(event["casualties"])
        self.assertIsNone(event["survivors"])
        snapshot = {"manifest": {"world_id": "test-world", "tick": 43200},
                    "world_events": [event]}
        self.assertEqual(annual_event(snapshot, 1)["event"], event)

    def test_duration(self):
        self.write(LEGACY, [(1, 100, "drought", 800, 1000, "Dry Year",
                            "drought", 1, 1, 43300)])
        self.assertEqual(self.read()[0]["expires_tick"], 43300)
        self.write(LEGACY, [(1, 100, "drought", 800, 1000, "Dry Year",
                            "drought", 1, 1, 100)])
        with self.assertRaises(ValueError):
            self.read()

    def test_reserved_catastrophic_face(self):
        record = (1, 100, 1, "Falling Star", "catastrophic", 4, 3, 1,
                  "reserved_no_effect", 1, 0, 0)
        self.write(SPECTRUM, [record])
        event = self.read()[0]
        self.assertEqual(event["face"], 1)
        self.assertEqual(event["conditional_face"], 4)
        self.assertIsNone(event["affected_tiles"])
        self.write(SPECTRUM, [(*record[:8], "mapped_rate", *record[9:])])
        with self.assertRaises(ValueError):
            self.read()

    def test_neutral_folklore_is_separate_from_evidence(self):
        record = (1, 100, 594, "Year of the Vorpal Bunny", "neutral", 0, 0, 12,
                  "neutral", 2, 0, 0)
        self.write(SPECTRUM, [record])
        event = self.read()[0]
        self.assertEqual(event, self.read()[0])
        self.assertEqual(event["title"], record[3])
        self.assertEqual(event["folklore"]["kind"], "fictional_folklore")
        self.assertIs(event["folklore"]["mechanical_effect"], False)
        self.assertIsNone(event["casualties"])
        self.assertIsNone(event["affected_tiles"])
        reserved = (1, 100, 1, "Falling Star", "catastrophic", 4, 3, 1,
                    "reserved_no_effect", 2, 0, 0)
        self.write(SPECTRUM, [reserved])
        self.assertNotIn("folklore", self.read()[0])

    def test_duplicate_or_missing_year(self):
        event = (1, 100, "normal", 1, 1000, "Ordinary", "normal", 1, 0, 0)
        self.write(LEGACY, [event, event])
        with self.assertRaises(ValueError):
            self.read()
        self.write(LEGACY, [event])
        with self.assertRaises(ValueError):
            self.read(86400)
        self.assertEqual(len(self.read(43201)), 1)

    def test_bad_face_or_calendar(self):
        for tick, face in ((0, 1), (100, 0), (100, 1001), (43201, 1)):
            self.write(LEGACY, [(1, tick, "normal", face, 1000, "Ordinary",
                                "normal", 1, 0, 0)])
            with self.assertRaises(ValueError):
                self.read(86400)


if __name__ == "__main__":
    unittest.main()
