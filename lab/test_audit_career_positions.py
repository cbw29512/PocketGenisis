"""Persistent position audit: chronology, vacancy and missing evidence."""
import csv
import tempfile
import unittest
from pathlib import Path

from audit_career_positions import audit


class CareerPositionAuditTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        info = dict(requested_seed=1, accepted_seed=42, cadence=100,
                    source_revision="a"*40, profile_identity=1, rules_id=2,
                    mechanic_bits=0)
        self.meta(self.root / "run.meta", info)
        self.folders = []
        for start, end in ((0, 100), (100, 200)):
            folder = self.root / "segments" / f"{start}-{end}.segment"
            folder.mkdir(parents=True)
            self.meta(folder / "segment.meta", dict(info, schema=2, metrics_scope="segment",
                      status="year", start_tick=start, end_tick=end))
            self.folders.append(folder)
        self.events(0, [(40, 3, 10, 0, 1, "appointed", 40, 1, 0)])
        self.events(1, [(100, 3, 10, 0, 1, "qualification_lost", 40, 1, 1),
                        (150, 4, 10, 0, 1, "appointed", 150, 2, 1)])
        self.snapshot(0, [(100, 10, 3, 40, 1, 0)])
        self.snapshot(1, [(200, 10, 4, 150, 2, 1)])

    def meta(self, path, values):
        path.write_text("".join(f"{k}={v}\n" for k, v in values.items()))

    def write(self, index, name, fields, records):
        with (self.folders[index] / f"seed-1.{name}.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(fields)
            writer.writerows(records)

    def events(self, index, records):
        self.write(index, "career-positions",
                   ("tick", "pixel_id", "building_local_id", "site_slot", "role_id",
                    "event", "since", "assignments", "vacancies"), records)

    def snapshot(self, index, records):
        self.write(index, "building-samples",
                   ("tick", "building_local_id", "manager_id", "manager_since",
                    "manager_assignments", "manager_vacancies"), records)

    def test_replay_and_boundary(self):
        result = audit(self.root, 200)
        self.assertEqual(result["events"], {"appointed": 2, "qualification_lost": 1})
        self.assertEqual(result["active_positions"], 1)
        self.assertEqual(result["completed_responsibility_ticks"], 60)

    def test_missing_departure(self):
        self.events(1, [])
        with self.assertRaisesRegex(ValueError, "do not reconcile"):
            audit(self.root, 200)

    def test_duplicate_appointment(self):
        self.events(1, [(150, 4, 10, 0, 1, "appointed", 150, 2, 1)])
        with self.assertRaisesRegex(ValueError, "Invalid career appointment"):
            audit(self.root, 200)

    def test_unexplained_departure(self):
        self.events(1, [(100, 3, 10, 0, 1, "worker_missing", 40, 1, 1)])
        with self.assertRaisesRegex(ValueError, "authoritative worker history"):
            audit(self.root, 200)

    def test_missing_file(self):
        (self.folders[1] / "seed-1.career-positions.csv").unlink()
        with self.assertRaises(OSError):
            audit(self.root, 200)
