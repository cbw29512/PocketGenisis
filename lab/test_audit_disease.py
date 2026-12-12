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



class ContinuousExposureTest(unittest.TestCase):
    def test_nonpulse_exposure_survives_segment_boundary(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from audit_pollution import PollutionReplay
            with tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                first, second = root / "one", root / "two"
                first.mkdir()
                second.mkdir()
                prefix = "seed-1"
                headers = {
                    "pollution": "tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after,provider_id,exposure_selected",
                    "water-treatment": "tick,recipient_id,level",
                    "disease-rolls": "tick,roll_kind,pixel_id,water_tile,organic_burden,water_before,water_after,water_source_tick,prevention_faces",
                    "services": "tick,manure_lost,pollution_recovered,pollution_burden,polluted_tiles,portable_gathered_water,portable_consumed_water,portable_water",
                    "pixels": "tick,event,pixel_id,carried_water,carried_water_source_plus_one,carried_water_source_burden,pending_water_tick,pending_water_burden,pending_water_tile_plus_one,pending_water_before,pending_water_prevention",
                }

                def write(folder, name, body):
                    (folder / f"{prefix}.{name}.csv").write_text(headers[name]+"\n"+body)

                pending = "30,sample,3,0,0,0,2,5,9,9,20\n"
                write(first, "pollution", "1,0,1,8,0,5,0,0,0,0,0\n2,0,3,8,5,5,3,9,8,0,1\n")
                write(first, "water-treatment", "2,3,2\n")
                write(first, "disease-rolls", "")
                write(first, "services", "0,0,0,0,0,0,0,0\n30,5,0,5,1,0,0,0\n")
                write(first, "pixels", "0,sample,3,0,0,0,0,0,0,0,0\n"+pending)
                write(second, "pollution", "")
                write(second, "water-treatment", "")
                write(second, "disease-rolls", "60,pollution_exposure,3,8,5,9,8,2,20\n")
                write(second, "services", "30,5,0,5,1,0,0,0\n60,5,0,5,1,0,0,0\n")
                write(second, "pixels", pending+"60,sample,3,0,0,0,0,0,0,0,0\n")
                replay = PollutionReplay(6000, "3")
                replay.segment(first, prefix, 0, 30)
                self.assertEqual(replay.pending[3], (8, 5, 9, 8, 2))
                replay.segment(second, prefix, 30, 60)
                self.assertEqual((replay.draws, replay.pending), (1, {}))

                # Revised unified treatment keeps the 200-face paid
                # benefit intact across checkpoints; legacy remains 20.
                revised = pending.replace(",20\n", ",200\n")
                write(first, "pixels", "0,sample,3,0,0,0,0,0,0,0,0\n"+revised)
                write(second, "pixels", revised+"60,sample,3,0,0,0,0,0,0,0,0\n")
                write(second, "disease-rolls", "60,pollution_exposure,3,8,5,9,8,2,200\n")
                replay = PollutionReplay(6000, "3", 100)
                replay.segment(first, prefix, 0, 30)
                replay.segment(second, prefix, 30, 60)
                self.assertEqual(replay.draws, 1)
                with self.assertRaisesRegex(ValueError, "Persisted pending water exposure"):
                    PollutionReplay(6000, "3").segment(first, prefix, 0, 30)
                write(first, "pixels", "0,sample,3,0,0,0,0,0,0,0,0\n"+pending)
                write(second, "pixels", pending+"60,sample,3,0,0,0,0,0,0,0,0\n")

                write(second, "disease-rolls", "60,pollution_exposure,3,8,5,9,8,2,30\n")
                replay = PollutionReplay(6000, "3")
                replay.segment(first, prefix, 0, 30)
                with self.assertRaisesRegex(ValueError, "matching actual contaminated drink or treatment"):
                    replay.segment(second, prefix, 30, 60)
                write(first, "pixels", "0,sample,3,0,0,0,0,0,0,0,0\n"+pending.replace(",5,9,9,20", ",4,9,9,20"))
                with self.assertRaisesRegex(ValueError, "Persisted pending water exposure"):
                    PollutionReplay(6000, "3").segment(first, prefix, 0, 30)
        finally:
            sys.path.pop(0)


class DiseaseEpisodeReplayTest(unittest.TestCase):
    def test_episode_d10_damage_and_resume(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from disease_episode_replay import EpisodeReplay, FIELDS, MAGNITUDE_FIELDS, severity_face, pulse_damage
            with tempfile.TemporaryDirectory() as tmp:
                first, second = Path(tmp)/"first", Path(tmp)/"second"
                first.mkdir()
                second.mkdir()
                prefix = "seed-1"
                seed = 42
                level = severity_face(seed, 3, 0, 60)
                damage = pulse_damage(0, level, 0, 0)
                def write(folder, name, header, body):
                    (folder/f"{prefix}.{name}.csv").write_text(header+"\n"+body)
                events = "tick,event,strain,pixel_id,immunity_pulses,infectious_contacts,health,"+",".join(MAGNITUDE_FIELDS)
                rolls = "tick,roll_kind,strain,pixel_id,success,drawn"
                people = "tick,event,pixel_id,death_cause,"+",".join(FIELDS)
                start = f"60,introduction,0,3,0,0,100,60,{level},0,0,0\n"
                def pulse(i):
                    return f"{60+60*i},damage,0,3,0,0,{100-i*damage},60,{level},{100-(i-1)*damage},0,0\n"
                write(first, "disease", events, start+pulse(1)+pulse(2))
                write(first, "disease-rolls", rolls, "")
                boundary = "180,sample,3,0,4,0,50,0,0,50\n"
                write(first, "pixels", people, "0,sample,3,0,0,0,50,0,0,50\n"+boundary)
                write(second, "disease", events, pulse(3))
                write(second, "disease-rolls", rolls, "")
                write(second, "pixels", people, boundary+"240,sample,3,0,3,0,50,0,0,50\n")
                replay = EpisodeReplay("2", seed)
                replay.segment(first, prefix, 0, 180)
                replay.segment(second, prefix, 180, 240)
                self.assertEqual((replay.damage_pulses, replay.health_lost), (3, 3*damage))
                for bad in ("", pulse(3).replace(f",60,{level},", f",60,{level%10+1},")):
                    write(second, "disease", events, bad)
                    replay = EpisodeReplay("2", seed)
                    replay.segment(first, prefix, 0, 180)
                    with self.assertRaisesRegex(ValueError, "damage pulse"):
                        replay.segment(second, prefix, 180, 240)
        finally:
            sys.path.pop(0)

    def test_infection_recovery_and_immunity_across_segments(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from disease_episode_replay import EpisodeReplay, FIELDS
            with tempfile.TemporaryDirectory() as tmp:
                first, second = Path(tmp)/"first", Path(tmp)/"second"
                first.mkdir()
                second.mkdir()
                prefix = "seed-1"
                def write(folder, name, header, body):
                    (folder/f"{prefix}.{name}.csv").write_text(header+"\n"+body)
                events = "tick,event,strain,pixel_id,immunity_pulses,infectious_contacts,health"
                rolls = "tick,roll_kind,strain,pixel_id,success,drawn"
                people = "tick,event,pixel_id,death_cause,"+",".join(FIELDS)
                write(first, "disease", events, "60,introduction,0,3,0,0,100\n")
                write(first, "disease-rolls", rolls, "")
                start = "0,sample,3,0,0,0,50,0,0,50\n"
                boundary = "180,sample,3,0,4,0,50,0,0,50\n"
                write(first, "pixels", people, start+boundary)
                write(second, "disease", events, "420,recovery,0,3,720,0,52\n")
                write(second, "disease-rolls", rolls, "420,recovery_immunity,0,3,1,1\n")
                write(second, "pixels", people, boundary+"480,sample,3,0,0,719,50,0,0,50\n")
                replay = EpisodeReplay()
                replay.segment(first, prefix, 0, 180)
                replay.segment(second, prefix, 180, 480)
                self.assertEqual((replay.infections, replay.recoveries), (1, 1))
                write(second, "disease-rolls", rolls, "420,recovery_immunity,0,3,0,1\n")
                replay = EpisodeReplay()
                replay.segment(first, prefix, 0, 180)
                with self.assertRaisesRegex(ValueError, "Immunity grant"):
                    replay.segment(second, prefix, 180, 480)
        finally:
            sys.path.pop(0)


if __name__ == "__main__":
    unittest.main()


class AnnualDiseaseCohortTest(unittest.TestCase):
    def test_seeded_complete_roster_and_minimum_selection(self):
        import sys
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from annual_disease_cohort import schedule, rank, CANDIDATE_FIELDS, ORIGIN_FIELDS
            from disease_episode_replay import EpisodeReplay, FIELDS, MAGNITUDE_FIELDS
            seed = 2345
            due = schedule(seed, 0, 43200)
            self.assertEqual(list(due), [4560])
            tick = next(iter(due))
            self.assertEqual((due[tick]["family"], due[tick]["severity"]), (5, 1))
            selected = min((3, 4), key=lambda actor: (rank(seed, 1, actor), actor))
            with tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                prefix = "seed-1"
                names = ("tick", "event", "strain", "pixel_id", "immunity_pulses",
                         "infectious_contacts", "health", *MAGNITUDE_FIELDS, *CANDIDATE_FIELDS, "x", "y")
                event_header = ",".join(names)+"\n"
                positions = {1:(0,0),2:(0,0),3:(5,5),4:(6,6),5:(0,0),6:(7,7)}
                def people(at):
                    return "".join(",".join(map(str,(at,"sample",actor,0,0,0,50,0,0,50,
                        0, 1 if actor==6 else 20, 1 if actor==6 else 0, 2 if actor==6 else 0,
                        *positions[actor])))+"\n" for actor in positions)
                (root/f"{prefix}.pixels.csv").write_text(
                    ",".join(("tick","event","pixel_id","death_cause",*FIELDS,*ORIGIN_FIELDS,"x","y"))+
                    "\n"+people(0)+people(43200))
                rows_by_actor = {actor: ",".join(map(str,(tick,"annual_candidate",1,actor,0,0,100,
                    0,0,0,0,0,0,50,*positions[actor])))+"\n" for actor in (3,4,5,6)}
                def verify(candidates, chosen, error=None):
                    (root/f"{prefix}.disease.csv").write_text(event_header+"".join(candidates))
                    (root/f"{prefix}.disease-rolls.csv").write_text(
                        "tick,roll_kind,strain,pixel_id,success,drawn,resistance\n"+
                        "".join(f"{tick},annual_exposure,1,{actor},0,1,50\n" for actor in chosen))
                    audit = EpisodeReplay("3",seed)
                    if error:
                        with self.assertRaisesRegex(ValueError,error):
                            audit.segment(root,prefix,0,43200)
                    else:
                        audit.segment(root,prefix,0,43200)
                        self.assertEqual((audit.annual_frames,audit.annual_candidates,audit.annual_selected),(1,4,1))
                verify(rows_by_actor.values(),[selected])
                verify([],[],"roster incomplete")
                verify([v for a,v in rows_by_actor.items() if a!=5],[selected],"roster incomplete")
                verify(rows_by_actor.values(),[],"eligible selection")
                verify(rows_by_actor.values(),[7-selected],"eligible selection")
                verify(rows_by_actor.values(),[5],"eligible selection")
                verify(rows_by_actor.values(),[6],"eligible selection")
        finally:
            sys.path.pop(0)
