"""Selected Pixel disease episode joins, corruption refusal and paging."""
import csv
import tempfile
import unittest
from pathlib import Path
from disease_episode_replay import severity_face, pulse_damage
from observatory_disease_history import disease_stream


class DiseaseHistoryTest(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.root = Path(t.name)
        self.first, self.second = self.root / "first.csv", self.root / "second.csv"
        self.life = dict(identity={"birth_tick": "1"}, death_tick=180, death_cause_code=5, death_receipt_ref="pixels:120:row:2")
        self.level = severity_face(42, 3, 0, 60)
        self.damage = pulse_damage(0, self.level, 0, 0)
        self.origin = (60, 3, 0, "introduction", 100, 0, 0, 60, self.level, 0, 0, 0, 0, 0)
        self.pulse = (120, 3, 0, "damage", 100-self.damage, 0, 0, 60, self.level, 100, 0, 0, 0, 0)
        self.final = (180, 3, 0, "damage", 0, 0, 0, 60, self.level, 1, 0, 0, 0, 0)
        self.fatal = (180, 3, 0, "fatal", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
        self.write(self.first, [self.origin, self.pulse])
        self.write(self.second, [self.final, self.fatal])

    @staticmethod
    def write(path, data):
        with path.open("w", newline="") as f:
            w = csv.writer(f)
            w.writerow("tick pixel_id strain event health immunity_pulses infectious_contacts onset_tick severity health_before hunger thirst candidate_illness candidate_resistance".split())
            w.writerows(data)

    def query(self, lower=0, upper=200):
        state = dict(active={}, fatal=False)
        return [r[3] for a,b,path in ((0,120,self.first),(120,200,self.second))
                for r in disease_stream(path,a,b,"3",lower,upper,self.life,state,42,"3")]

    def test_fatal_episode_crosses_restart_and_page(self):
        onset, terminal = self.query()
        self.assertEqual(onset["episode_ref"], terminal["episode_ref"])
        self.assertNotEqual(onset["event_ref"], terminal["event_ref"])
        self.assertEqual(terminal["evidence_refs"], ["disease:0:row:1", "disease:120:row:1", "disease:120:row:2", "pixels:120:row:2"])
        self.assertEqual(self.query(180), [terminal])
        self.assertEqual(self.query(0,60), [onset])

    def test_missing_or_altered_terminal_refused_even_outside_page(self):
        for data in ([self.final], [self.fatal], [self.final, self.fatal, self.fatal],
                     [(*self.final[:7],120,*self.final[8:]),self.fatal], []):
            with self.subTest(data=data), self.assertRaises(ValueError):
                self.write(self.second, data)
                self.query(0,60)

    def test_wrong_death_cause_refused(self):
        self.life["death_cause_code"] = 2
        with self.assertRaises(ValueError):
            self.query()
