import unittest
from audit_work_accidents import replay, DOMAIN
from audit_predator_prefix import next_word


class AccidentReplayTest(unittest.TestCase):
    def test_disaster_precedes_accident_only_in_new_profile(self):
        from audit_work_accidents import earlier_death
        for cause in range(1, 8):
            self.assertTrue(earlier_death(cause, None))
        self.assertTrue(earlier_death(11, "4"))
        self.assertFalse(earlier_death(11, "3"))
        self.assertFalse(earlier_death(8, "4"))
        self.assertFalse(earlier_death(9, "4"))
        self.assertFalse(earlier_death(10, "4"))

    def test_actual_roll_and_damage(self):
        actor,tick=3,600
        for seed in range(1,100000):
            _,a=next_word(seed^DOMAIN)
            _,b=next_word(a^actor)
            state,n=next_word(b^tick)
            if n%1000==0:
                _,d=next_word(state)
                if d%1000>=490:
                    break
        else:
            self.fail("no lethal fixture")
        row=dict(actor_id=actor,tick=tick,winning_faces=1,total_faces=1000,
                 roll=0,damage_roll=d%1000,health_before=50,health_after=0,damage=50)
        replay(seed,row)
        row["injury_severity"]=1+(d%1000)//100
        replay(seed,row)
        row["injury_severity"]=0
        with self.assertRaisesRegex(ValueError,"injury severity mismatch"):
            replay(seed,row)
        row["injury_severity"]=1+(d%1000)//100
        row["damage"]=49
        with self.assertRaisesRegex(ValueError,"dice or damage mismatch"):
            replay(seed,row)
