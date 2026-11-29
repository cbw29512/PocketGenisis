"""Synthetic evidence checks; real world invariants are also tested in C++."""
import csv
import tempfile
import unittest
from pathlib import Path
from audit_millennium import audit_people


class AuditTests(unittest.TestCase):
    def write(self, folder, rows):
        path = Path(folder) / "people.csv"
        with path.open("w", newline="") as dest:
            writer = csv.DictWriter(dest, fieldnames=rows[0].keys())
            writer.writeheader()
            writer.writerows(rows)
        return path

    def person(self, ident, tick, event="sample", birth=0, raw=50, health=100):
        return dict(pixel_id=ident, tick=tick, event=event, birth_tick=birth,
                    parent1=1 if ident > 2 else 0, parent2=2 if ident > 2 else 0,
                    strength=raw, health=health, physical_age_percent=100,
                    gathering_xp=0, gathering_level=0)

    def test_cohorts_and_rank(self):
        with tempfile.TemporaryDirectory() as d:
            rows = [self.person(1, 100), self.person(2, 100),
                    self.person(3, 1, "birth", 1),
                    self.person(3, 20, "death", 1, health=0),
                    self.person(4, 100, birth=99)]
            cohorts, ranks = audit_people(self.write(d, rows), 100, 2, 1, 10)
            self.assertEqual(cohorts["2"], [0, 1])
            self.assertEqual(ranks, {"0": 4})

    def test_changed_birth_roll_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            rows = [self.person(1, 0), self.person(1, 100, raw=99),
                    self.person(2, 100)]
            with self.assertRaisesRegex(ValueError, "Changed core"):
                audit_people(self.write(d, rows), 100, 0, 0, 10)

    def test_founder_decline_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            rows = [self.person(1, 100), self.person(2, 100)]
            rows[0]["physical_age_percent"] = 75
            with self.assertRaisesRegex(ValueError, "Founder age penalty"):
                audit_people(self.write(d, rows), 100, 0, 0, 10)

    def test_missing_terminal_sample_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            rows = [self.person(1, 100), self.person(2, 99)]
            with self.assertRaisesRegex(ValueError, "Missing terminal"):
                audit_people(self.write(d, rows), 100, 0, 0, 10)


if __name__ == "__main__":
    unittest.main()
