import csv
import tempfile
import unittest
from pathlib import Path
from audit_teaching_work import FIELDS, audit, paid_rows
from audit_career_time import tracked_roles


class TeachingWorkTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.a = self.root / "a"; self.b = self.root / "b"
        self.a.mkdir(); self.b.mkdir()
        self.info = dict(requested_seed="1", teaching_work_version="1",
                         career_work_time_version="13", recovery_runtime_version="4",
                         material_work_version="3")
        self.first = dict(zip(FIELDS, (60, 4, 3, 1, 5, 0, 0, 0, 1, 0, 6000, 60)))
        self.second = dict(self.first, tick=120, pixel_id=5, teaching_credit_before=6000,
                           teaching_credit_after=2000, teaching_interval=59)
        self.informal = dict(self.first, tick=180, teacher_level=0, teaching_credit_before=0,
                             teaching_credit_after=0, teaching_interval=0, teacher_id=1)

    def write(self, folder, records):
        with (folder / "seed-1.research-rolls.csv").open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=FIELDS)
            writer.writeheader(); writer.writerows(records)

    def replay(self, second):
        self.write(self.a, [self.first]); self.write(self.b, second)
        return audit([(0, 100, self.a), (100, 200, self.b)], self.info)

    def test_real_paid_cadence_and_sparse_role(self):
        result = self.replay([self.second, self.informal])
        self.assertEqual(result["paid_lessons"], 2)
        self.assertEqual(result["saved_interval_ticks"], 1)
        self.assertEqual(result["fractional_credit"], 2000)
        self.assertEqual(list(paid_rows(self.b, "seed-1")), [(120, 3, 13)])
        self.assertIn(13, tracked_roles(self.info))
        self.assertNotIn(12, tracked_roles(self.info))
        with self.assertRaises(ValueError):
            tracked_roles(dict(self.info, teaching_work_version="0"))

    def test_tampering_and_no_unpaid_credit(self):
        for bad in (dict(self.second, teaching_credit_before=0),
                    dict(self.second, teaching_credit_after=3000),
                    dict(self.second, tick=119),
                    dict(self.second, teacher_id=1), dict(self.second, teacher_id=5),
                    dict(self.second, teacher_level=0),
                    dict(self.second, event_kind=2)):
            with self.assertRaises(ValueError):
                self.replay([bad])
        with self.assertRaises(ValueError):
            self.replay([self.second, dict(self.informal, teaching_credit_after=1)])

if __name__ == "__main__":
    unittest.main()
