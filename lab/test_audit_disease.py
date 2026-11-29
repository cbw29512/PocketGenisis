"""Deterministic synthetic evidence; no outbreak tuning or real pathogen models."""
import tempfile
import unittest
from pathlib import Path

from lab.audit_disease import audit


class DiseaseAuditTests(unittest.TestCase):
    def fixture(self, folder):
        path = Path(folder) / "seed-43-natural.csv"
        path.write_text("tick,status,disease\n360,complete,1\n")
        path.with_suffix(".pixels.csv").write_text(
            "tick,pixel_id,birth_tick,event,death_cause\n"
            "0,1,0,sample,0\n0,2,0,sample,0\n"
            "1,3,1,birth,0\n1,4,1,birth,0\n"
            "240,3,1,death,5\n360,4,1,sample,0\n")
        path.with_suffix(".disease.csv").write_text(
            "tick,pixel_id,strain,event,x,y,immunity_pulses,infectious_contacts,health\n"
            "60,1,0,introduction,1,1,0,0,100\n"
            "120,3,0,transmission,1,1,0,1,10\n"
            "180,4,0,transmission,1,1,0,1,100\n"
            "240,3,0,fatal,1,1,0,0,0\n"
            "300,1,0,recovery,1,1,2,0,80\n")
        return path

    def test_fatal_reconciliation_and_censoring(self):
        with tempfile.TemporaryDirectory() as folder:
            result = audit(self.fixture(folder))
            self.assertEqual(result["fatal_mortals"], 1)
            self.assertEqual(result["ongoing_episodes_at_horizon"], 1)
            self.assertEqual(result["events"]["transmission"], 2)

    def test_missing_fatal_event_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            path = self.fixture(folder)
            ledger = path.with_suffix(".disease.csv")
            ledger.write_text(ledger.read_text().replace(
                "240,3,0,fatal,1,1,0,0,0\n", ""))
            with self.assertRaisesRegex(ValueError, "do not reconcile"):
                audit(path)

    def test_duplicate_infection_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            path = self.fixture(folder)
            ledger = path.with_suffix(".disease.csv")
            ledger.write_text(ledger.read_text().replace(
                "180,4,0,transmission", "180,3,0,transmission"))
            with self.assertRaisesRegex(ValueError, "Invalid infection transition"):
                audit(path)

    def test_live_run_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            path = self.fixture(folder)
            path.write_text("tick,status,disease\n360,sample,1\n")
            with self.assertRaisesRegex(ValueError, "Not a terminal"):
                audit(path)


if __name__ == "__main__":
    unittest.main()
