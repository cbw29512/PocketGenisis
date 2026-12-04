"""Regressions for impossible intermediate building progress and attribution."""
import csv
import tempfile
import unittest
from pathlib import Path

from observatory_building_events import EVENT_FIELDS, SAMPLE_FIELDS, COUNT_FIELDS, read_building_events
from observatory_buildings import building_history

WORLD_ID = "11111111-1111-4111-8111-111111111111"


class BuildingHistoryContinuityTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.events = self.root / "events.csv"
        self.samples = self.root / "samples.csv"
        self.counts = self.root / "counts.csv"

    @staticmethod
    def write(path, fields, records):
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(fields)
            writer.writerows(records)

    @staticmethod
    def event_rows(completion_builder=1):
        return [
            (100, "started", 100, "Campfire", 0, 64, 64, 0, 100, 0,
             1, 0, 20, "building", "", ""),
            (300, "completed", 100, "Campfire", 0, 64, 64, 0, 100, 300,
             completion_builder, 20, 20, "complete", "", ""),
        ]

    @staticmethod
    def sample(tick, stage="building", work=10, finished=0,
               last_work=150, builder=1):
        return [tick, 100, "Campfire", 0, 64, 64, 0, 100, finished,
                last_work, builder, stage, work, 20] + [""] * 10

    def write_run(self, samples):
        self.write(self.events, EVENT_FIELDS, self.event_rows())
        self.write(self.samples, SAMPLE_FIELDS, samples)
        self.write(self.counts, COUNT_FIELDS,
                   [(int(row[0]), 1) for row in samples])

    def audit(self, people=None):
        return building_history(self.events, self.samples, self.counts,
                                WORLD_ID, 300, people=people)

    def test_rejects_work_regression_between_snapshots(self):
        self.write_run([
            self.sample(150, work=10, last_work=150),
            self.sample(250, work=5, last_work=250),
            self.sample(300, "complete", 20, 300, 300, ""),
        ])
        with self.assertRaisesRegex(ValueError, "work regressed"):
            self.audit()

    def test_rejects_last_work_clock_regression(self):
        self.write_run([
            self.sample(150, work=10, last_work=150),
            self.sample(250, work=10, last_work=140),
            self.sample(300, "complete", 20, 300, 300, ""),
        ])
        with self.assertRaisesRegex(ValueError, "work regressed"):
            self.audit()

    def test_rejects_work_increase_without_newer_work_tick(self):
        self.write_run([
            self.sample(150, work=10, last_work=150),
            self.sample(250, work=15, last_work=150),
            self.sample(300, "complete", 20, 300, 300, ""),
        ])
        with self.assertRaisesRegex(ValueError, "newer work tick"):
            self.audit()

    def test_rejects_builder_dead_at_intermediate_snapshot(self):
        self.write_run([
            self.sample(150, work=10, last_work=150),
            self.sample(300, "complete", 20, 300, 300, ""),
        ])
        people = {"1": {"birth_tick": 0, "death_tick": 140}}
        with self.assertRaisesRegex(ValueError, "deceased Pixel"):
            self.audit(people)

    def test_rejects_completion_by_a_different_builder(self):
        self.write(self.events, EVENT_FIELDS, self.event_rows(completion_builder=2))
        with self.assertRaisesRegex(ValueError, "Completion builder"):
            read_building_events(self.events, WORLD_ID, 300)


if __name__ == "__main__":
    unittest.main()
