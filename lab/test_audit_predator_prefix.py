import unittest

from audit_predator_prefix import replay, next_word, draws, DOMAIN


class PredatorReplayTest(unittest.TestCase):
    def test_splitmix_reference(self):
        self.assertEqual(next_word(0)[1], 0xE220A8397B1DCDAF)

    def test_failed_gate_and_corruption(self):
        seed, ident, tick = 42, 3, 600
        rng = draws(seed, ident, tick)
        next(rng)
        gate = rng.send(1000)
        self.assertGreaterEqual(gate, 1)
        row = dict(pixel_id=ident, tick=tick, risk=50, health_before=100,
                   gate=gate, winning_faces=1, species_ticket=65535, category_roll=100,
                   species=7, encounter_kind=1, attack_roll=1000, escape_roll=1000,
                   damage_roll=1000, attack_threshold_bp=0, escape_threshold_bp=0,
                   damage=0, outcome=0, health_after=100)
        row.update({f"animals_{i}":int(i==6) for i in range(7)})
        replay(row, seed)
        row["injury_severity"]=0
        replay(row, seed)
        row["injury_severity"]=1
        with self.assertRaisesRegex(ValueError, "dice or outcome mismatch"):
            replay(row, seed)
        row["injury_severity"]=0
        row["health_after"]=99
        with self.assertRaisesRegex(ValueError, "dice or outcome mismatch"):
            replay(row, seed)
