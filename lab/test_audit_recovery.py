import csv
import tempfile
import unittest
from pathlib import Path
from audit_recovery import audit, FIELDS, policy, assessment_face


class RecoveryAuditTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.seed = 47
        self.event = next(e for e in range(1, 10000)
                          if assessment_face(self.seed, 4, e, 1) >= 100
                          and assessment_face(self.seed, 4, e, 2) < 300)
        self.start = 100
        self.due = self.start + policy(8, 1, 0, "4")[0]
        self.paid_tick = self.due + 1
        self.end = self.paid_tick + policy(8, 2, 5, "4")[0]
        self.admit = dict.fromkeys(FIELDS, 0)
        self.admit.update(tick=self.start, kind=1, pixel_id=4, event_id=self.event,
                          source=3, severity=8, wound_points=30, rule=1, start=self.start,
                          due=self.due, winning_faces=100, status=1, assessment_roll=1000)
        self.failed = dict(self.admit, tick=self.due, kind=2, assessed_tick=self.due, status=3,
                           assessment_roll=assessment_face(self.seed, 4, self.event, 1),
                           health_before=70, health_after=70)
        self.treated = dict(self.admit, tick=self.paid_tick, kind=4, rule=2, care_level=5,
                            due=self.end, winning_faces=350, treatment_tick=self.paid_tick,
                            provider_id=3, wood_paid=1)
        self.healed = dict(self.treated, tick=self.end, kind=2, assessed_tick=self.end,
                           status=2, assessment_roll=assessment_face(self.seed, 4, self.event, 2),
                           health_before=70, health_after=100, restored=30, wood_paid=0)

    def write(self, folder, records):
        folder.mkdir(exist_ok=True)
        with (folder / "seed-1.recovery.csv").open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=FIELDS)
            writer.writeheader()
            writer.writerows(records)

    def report(self, first, second, version="4"):
        a, b = self.root / "a", self.root / "b"
        self.write(a, first); self.write(b, second)
        return audit([(0, self.due, a), (self.due, self.end, b)],
                     {"accepted_seed": str(self.seed), "active_capacity": "4096",
                      "recovery_runtime_version": version}, "seed-1")

    def test_actual_policy_and_across_segments(self):
        result = self.report([self.admit, self.failed], [self.treated, self.healed])
        self.assertEqual(result["paid_level_counts"], {"5": 1})
        self.assertEqual(result["active_episodes"], 0)
        self.assertEqual(result["recovered"], 1)
        for severity in range(1, 11):
            for level in range(1, 6):
                _, faces = policy(severity, 2, level, "4")
                self.assertEqual(faces, min(999, policy(severity, 2, 1, "3")[1] + 10*level))
                self.assertLess(faces, 1000)

    def test_forged_level_threshold_roll_and_missing_assessment(self):
        for bad in (dict(self.treated, winning_faces=351), dict(self.treated, care_level=4),
                    dict(self.treated, wood_paid=0), dict(self.treated, restored=1)):
            with self.assertRaises(ValueError):
                self.report([self.admit, self.failed], [bad, self.healed])
        for bad in (dict(self.healed, assessment_roll=(self.healed["assessment_roll"]+1)%1000),
                    dict(self.healed, restored=29), dict(self.healed, winning_faces=349)):
            with self.assertRaises(ValueError):
                self.report([self.admit, self.failed], [self.treated, bad])
        with self.assertRaisesRegex(ValueError, "Missing due"):
            self.report([self.admit, self.failed], [self.treated])
        with self.assertRaises(ValueError):
            self.report([self.admit, self.failed], [self.treated, self.treated, self.healed])

    def test_legacy_fixed_level_and_threshold(self):
        old = dict(self.treated, care_level=1, winning_faces=300)
        healed = dict(self.healed, care_level=1, winning_faces=300)
        self.assertEqual(self.report([self.admit, self.failed], [old, healed], "3")["recovered"], 1)
        with self.assertRaises(ValueError):
            self.report([self.admit, self.failed], [self.treated, self.healed], "3")

if __name__ == "__main__":
    unittest.main()
