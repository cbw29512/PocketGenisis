"""Receipt-chain and census tests for the unified mandatory guardian audit."""
import csv
import tempfile
import unittest
from pathlib import Path

from audit_guardianship_prefix import audit, CARE, LIFE


class GuardianshipAuditTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.info = {"requested_seed": "1", "guardianship_evidence_version": "1"}
        first, second = (Path(tmp.name) / name for name in ("first", "second"))
        first.mkdir()
        second.mkdir()
        self.segments = [(0, 100, first), (100, 200, second)]
        self.care = [[(20, 5, 0, 6, "food")], [(140, 5, 6, 7, "water")]]
        def founder(tick, ident):
            return (tick, "sample", ident, 0, 0, 0, 0)
        def pixel(tick, event, ident, guardian=0):
            return (tick, event, ident, guardian, 1, 3, 4) if ident == 5 else (tick, event, ident, guardian, 0, 1, 2)
        self.life = [
            [*(pixel(0, "creation", i) for i in (3, 4, 6, 7)),
             founder(0, 1), founder(0, 2), *(pixel(0, "sample", i) for i in (3, 4, 6, 7)),
             (1, "birth", 5, 0, 1, 3, 4),
             pixel(10, "death", 3), pixel(10, "death", 4),
             founder(100, 1), founder(100, 2), pixel(100,"sample", 5, 6),
             pixel(100, "sample", 6), pixel(100, "sample", 7)],
            [founder(100, 1), founder(100, 2), pixel(100,"sample", 5, 6),
             pixel(100, "sample", 6), pixel(100, "sample", 7),
             pixel(120, "death", 6), pixel(170, "death", 5, 7),
             founder(200, 1), founder(200, 2), pixel(200, "sample", 7)],
        ]

    def replay(self):
        for index, (_, _, folder) in enumerate(self.segments):
            for name, fields, values in (("guardianship", CARE, self.care[index]),
                                         ("pixels", LIFE, self.life[index])):
                with (folder / f"seed-1.{name}.csv").open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(fields)
                    writer.writerows(values)
        return audit(self.segments, self.info)

    def test_actual_transition_chain_survives_segment_boundary_and_death(self):
        result = self.replay()
        self.assertEqual((result["assignments"], result["replacements"], result["living_mortals"]),
                         (2, 1, 1))

    def test_missing_receipt_cannot_be_hidden_by_later_snapshot(self):
        self.care[0].clear()
        with self.assertRaisesRegex(ValueError, "guardian state disagrees"):
            self.replay()

    def test_missing_replacement_detected_in_retired_child_record(self):
        self.care[1].clear()
        with self.assertRaisesRegex(ValueError, "guardian state disagrees"):
            self.replay()

    def test_forged_prior_guardian_rejected_even_with_matching_end_snapshot(self):
        self.care[1] = [(140, 5, 0, 7, "water")]
        with self.assertRaisesRegex(ValueError, "Invalid guardianship transition"):
            self.replay()

    def test_restart_duplicate_rejected(self):
        self.care[1].insert(0, (100, 5, 0, 6, "food"))
        with self.assertRaisesRegex(ValueError, "Invalid guardianship transition"):
            self.replay()

    def test_origin_tick_care_is_the_next_step_not_duplicate_checkpoint(self):
        # Guardian 6 dies at the previous segment's final step; a new
        # guardian may provide care at the resumed segment's origin.
        self.life[0].insert(-5, (100, "death", 6, 0, 0, 1, 2))
        self.life[0] = [r for r in self.life[0] if r[:3] != (100, "sample", 6)]
        self.life[1] = [r for r in self.life[1] if r[:3] not in ((100, "sample", 6), (120, "death", 6))]
        self.care[1] = [(100, 5, 6, 7, "food")]
        self.assertEqual(self.replay()["replacements"], 1)

    def test_missing_boundary_sample_rejected(self):
        self.life[1].pop(2)
        with self.assertRaisesRegex(ValueError, "Incomplete guardianship boundary census"):
            self.replay()
