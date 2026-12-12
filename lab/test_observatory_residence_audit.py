"""Independent physical housing replay across checkpoint and retirement."""
import csv
import tempfile
import unittest
from pathlib import Path

from audit_residence_prefix import ResidenceAudit, RECEIPT, LIFECYCLE, BUILDINGS, COUNTS


class ResidenceAuditTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folders = [Path(tmp.name)/str(n) for n in range(2)]
        for folder in self.folders:
            folder.mkdir()

        def people(tick, ids):
            return [(tick, "sample", i, 0) for i in ids]

        def hut(tick, slot, a, b):
            return (tick, slot, "Shelter", "complete", 100, int(bool(a))+int(bool(b)), 2, a, b)

        self.data = [
            {"pixels": [*( (0, "creation", i, 0) for i in (3, 4, 5)),
                        *people(0, (1, 2, 3, 4, 5)), *people(100, (1, 2, 3, 4, 5))],
             "residence": [(20, 3, 1, 20, "admitted"), (20, 4, 1, 20, "admitted")],
             "building-samples": [hut(100, 1, 3, 4)],
             "building-counts": [(0, 0), (100, 1)]},
            {"pixels": [*people(100, (1, 2, 3, 4, 5)), (170, "death", 4, 0),
                        *people(200, (1, 2, 3, 5))],
             "residence": [(110, 3, 1, 20, "absence"), (110, 3, 6, 110, "admitted"),
                           (170, 4, 1, 20, "death")],
             "building-samples": [hut(100, 1, 3, 4), hut(200, 1, 0, 0), hut(200, 6, 3, 0)],
             "building-counts": [(100, 1), (200, 2)]},
        ]

    def replay(self):
        a = ResidenceAudit()
        for n, folder in enumerate(self.folders):
            for name, fields in (("pixels", LIFECYCLE), ("residence", RECEIPT),
                                 ("building-samples", BUILDINGS), ("building-counts", COUNTS)):
                with (folder/f"seed-1.{name}.csv").open("w", newline="") as f:
                    writer = csv.writer(f)
                    writer.writerow(fields)
                    writer.writerows(self.data[n][name])
            a.segment(folder, "seed-1", 100*n, 100*(n+1))
        return a.report()

    def test_cross_segment_move_and_actual_death_release(self):
        report = self.replay()
        self.assertEqual(report["occupied"], 1)
        self.assertEqual(report["transitions"], {"admitted": 3, "absence": 1, "death": 1})

    def test_missing_claim_refused_even_with_correct_snapshot(self):
        self.data[0]["residence"].pop()
        with self.assertRaisesRegex(ValueError, "disagree with physical beds"):
            self.replay()

    def test_duplicate_claim_refused(self):
        self.data[0]["residence"].append((20, 3, 1, 20, "admitted"))
        with self.assertRaisesRegex(ValueError, "duplicate bed claim"):
            self.replay()

    def test_wrong_release_reason_refused(self):
        self.data[1]["residence"][-1] = (170, 4, 1, 20, "absence")
        with self.assertRaisesRegex(ValueError, "death attribution"):
            self.replay()

    def test_missing_death_release_refused(self):
        self.data[1]["residence"].pop()
        with self.assertRaisesRegex(ValueError, "Missing death release"):
            self.replay()

    def test_restart_with_same_occupancy_count_wrong_id_refused(self):
        self.data[1]["building-samples"][0] = (100, 1, "Shelter", "complete", 100, 2, 2, 3, 5)
        with self.assertRaisesRegex(ValueError, "disagree with physical beds"):
            self.replay()
