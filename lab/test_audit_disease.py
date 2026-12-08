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



class SpatialPollutionTest(unittest.TestCase):
    def test_spatial_replay_and_forged_exposure(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from audit_pollution import PollutionReplay
            with tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                prefix = "seed-1"
                (root / f"{prefix}.pollution.csv").write_text(
                    "tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after\n"
                    "1,0,1,8,0,5,0,0,0\n60,0,3,8,5,5,3,9,8\n60,1,2,8,5,1,0,0,0\n")
                rolls = root / f"{prefix}.disease-rolls.csv"
                rolls.write_text("tick,roll_kind,pixel_id,water_tile,organic_burden,water_before,water_after\n"
                                 "60,pollution_exposure,3,8,5,9,8\n")
                (root / f"{prefix}.services.csv").write_text(
                    "tick,manure_lost,pollution_recovered,pollution_burden,polluted_tiles\n"
                    "0,0,0,0,0\n60,5,4,1,1\n")
                replay = PollutionReplay(6000)
                replay.segment(root, prefix, 0, 60)
                self.assertEqual((replay.burden, replay.draws), ({8: 1}, 1))
                rolls.write_text(rolls.read_text().replace(",3,8,5,9,8", ",3,9,5,9,8"))
                with self.assertRaisesRegex(ValueError, "matching actual contaminated drink"):
                    PollutionReplay(6000).segment(root, prefix, 0, 60)
        finally:
            sys.path.pop(0)



class CarriedWaterProvenanceTest(unittest.TestCase):
    def test_collection_burden_survives_cleanup_and_segment_restart(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from audit_pollution import PollutionReplay
            with tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                prefix = "seed-1"
                (root / f"{prefix}.pollution.csv").write_text(
                    "tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after,provider_id\n"
                    "1,0,1,8,0,5,0,0,0,0\n"
                    "2,0,4,8,5,5,3,20,19,3\n"
                    "3,0,2,8,5,0,0,0,0,0\n"
                    "60,0,5,8,5,5,4,1,0,3\n")
                rolls = root / f"{prefix}.disease-rolls.csv"
                rolls.write_text("tick,roll_kind,pixel_id,water_tile,organic_burden,water_before,water_after\n"
                                 "60,pollution_exposure,4,8,5,1,0\n")
                (root / f"{prefix}.services.csv").write_text(
                    "tick,manure_lost,pollution_recovered,pollution_burden,polluted_tiles,"
                    "portable_gathered_water,portable_consumed_water,portable_water\n"
                    "0,0,0,0,0,0,0,0\n60,5,5,0,0,1,1,0\n")
                (root / f"{prefix}.pixels.csv").write_text(
                    "tick,event,pixel_id,carried_water,carried_water_source_plus_one,carried_water_source_burden\n"
                    "0,sample,1,0,0,0\n60,sample,3,0,0,0\n60,sample,4,0,0,0\n")
                replay = PollutionReplay(6000, "2")
                replay.segment(root, prefix, 0, 60)
                self.assertEqual((replay.gathered, replay.consumed, replay.draws), (1, 1, 1))
                rolls.write_text(rolls.read_text().replace(",8,5,1,0", ",8,1,1,0"))
                with self.assertRaisesRegex(ValueError, "matching actual contaminated drink"):
                    PollutionReplay(6000, "2").segment(root, prefix, 0, 60)
        finally:
            sys.path.pop(0)
