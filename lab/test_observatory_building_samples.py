"""Historical building snapshots must agree with events already committed at that tick."""
import csv
import tempfile
import unittest
from pathlib import Path

from observatory_building_events import COUNT_FIELDS, EVENT_FIELDS, SAMPLE_FIELDS
from observatory_buildings import building_history

WORLD_ID = "11111111-1111-4111-8111-111111111111"


class HistoricalBuildingSampleTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.events = self.root / "events.csv"
        self.samples = self.root / "samples.csv"
        self.counts = self.root / "counts.csv"

    def tearDown(self):
        self.temporary.cleanup()

    @staticmethod
    def write(path, fields, records):
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(fields)
            writer.writerows(records)

    @staticmethod
    def campfire_sample(tick, stage="building", work=10, finished=0,
                        last_work=150, builder=1):
        return [tick, 100, "Campfire", 0, 64, 64, 0, 100, finished,
                last_work, builder, stage, work, 20] + [""] * 10

    def campfire_run(self, early=None, final=None, counts=None):
        events = [
            (100, "started", 100, "Campfire", 0, 64, 64, 0, 100, 0,
             1, 0, 20, "building", "", ""),
            (200, "completed", 100, "Campfire", 0, 64, 64, 0, 100, 200,
             1, 20, 20, "complete", "", ""),
        ]
        early = early or self.campfire_sample(150)
        final = final or self.campfire_sample(
            300, "complete", 20, 200, 200, "")
        counts = counts or [(0, 0), (150, 1), (300, 1)]
        self.write(self.events, EVENT_FIELDS, events)
        self.write(self.samples, SAMPLE_FIELDS, [early, final])
        self.write(self.counts, COUNT_FIELDS, counts)

    def audit(self):
        return building_history(self.events, self.samples, self.counts, WORLD_ID, 300)

    def test_accepts_valid_intermediate_and_final_states(self):
        self.campfire_run()
        buildings, events = self.audit()
        self.assertEqual(len(buildings), 1)
        self.assertEqual([event["event_kind"] for event in events],
                         ["started", "completed"])

    def test_rejects_historical_stage_change_before_completion(self):
        early = self.campfire_sample(150)
        early[11] = "complete"
        self.campfire_run(early=early)
        with self.assertRaisesRegex(ValueError, "stage or work"):
            self.audit()

    def test_rejects_historical_builder_mismatch(self):
        early = self.campfire_sample(150)
        early[10] = 2
        self.campfire_run(early=early)
        with self.assertRaisesRegex(ValueError, "active construction"):
            self.audit()

    def test_rejects_historical_work_and_clock_regressions(self):
        for work, last_work in ((21, 150), (10, 99)):
            with self.subTest(work=work, last_work=last_work):
                early = self.campfire_sample(150, work=work, last_work=last_work)
                self.campfire_run(early=early)
                with self.assertRaisesRegex(ValueError, "historical building sample values"):
                    self.audit()

    def test_rejects_sample_before_construction(self):
        early = self.campfire_sample(99)
        self.campfire_run(early=early)
        with self.assertRaisesRegex(ValueError, "permanent identity"):
            self.audit()

    def test_rejects_missing_building_at_intermediate_boundary(self):
        self.campfire_run(counts=[(0, 0), (150, 0), (300, 1)])
        with self.assertRaisesRegex(ValueError, "does not reconcile"):
            self.audit()

    def test_rejects_duplicate_building_at_intermediate_boundary(self):
        early = self.campfire_sample(150)
        self.write(self.events, EVENT_FIELDS, [
            (100, "started", 100, "Campfire", 0, 64, 64, 0, 100, 0,
             1, 0, 20, "building", "", ""),
            (200, "completed", 100, "Campfire", 0, 64, 64, 0, 100, 200,
             1, 20, 20, "complete", "", ""),
        ])
        self.write(self.samples, SAMPLE_FIELDS,
                   [early, early, self.campfire_sample(300, "complete", 20, 200, 200, "")])
        self.write(self.counts, COUNT_FIELDS, [(0, 0), (150, 2), (300, 1)])
        with self.assertRaisesRegex(ValueError, "Duplicate building identity"):
            self.audit()

    def shelter_run(self, final_repairer="2", final_repair_tick="250"):
        events = [
            (100, "started", 100, "Shelter", 1, 64, 64, 0, 100, 0,
             1, 0, 40, "building", "", ""),
            (200, "completed", 100, "Shelter", 1, 64, 64, 0, 100, 200,
             1, 40, 40, "complete", "", ""),
            (250, "repaired", 100, "Shelter", 1, 64, 64, 0, 100, 200,
             "", 40, 40, "complete", 90, 2),
        ]
        def sample(tick):
            return [tick, 100, "Shelter", 1, 64, 64, 0, 100, 200, 200,
                    "", "complete", 40, 40, 90, final_repair_tick,
                    final_repairer, "", "", "", "", "", "", ""]
        self.write(self.events, EVENT_FIELDS, events)
        self.write(self.samples, SAMPLE_FIELDS, [sample(275), sample(300)])
        self.write(self.counts, COUNT_FIELDS, [(0, 0), (275, 1), (300, 1)])

    def test_rejects_historical_repairer_mismatch(self):
        self.shelter_run(final_repairer="3")
        with self.assertRaisesRegex(ValueError, "repair provenance"):
            self.audit()

    def test_rejects_historical_repair_tick_mismatch(self):
        self.shelter_run(final_repair_tick="249")
        with self.assertRaisesRegex(ValueError, "repair provenance"):
            self.audit()


if __name__ == "__main__":
    unittest.main()
