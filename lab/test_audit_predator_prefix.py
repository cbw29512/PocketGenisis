import unittest

from audit_predator_prefix import replay, next_word, draws, DOMAIN


class PredatorReplayTest(unittest.TestCase):
    def test_splitmix_reference(self):
        self.assertEqual(next_word(0)[1], 0xE220A8397B1DCDAF)

    def test_conditional_predator_damage(self):
        seen = set()
        escaped = False
        for seed in range(1, 100001):
            rng = draws(seed, 3, 600)
            def die(faces):
                next(rng)
                return rng.send(faces)
            gate = die(1000)
            if gate >= 64:
                continue
            ticket, category = die(64), die(100)
            if category >= 15:
                continue
            attack, escape = die(1000), die(1000)
            severity, detail = (die(10)+1, die(100)+1) if escape >= 500 else (0, 0)
            raw = (severity-1)*100+detail-1 if severity else 1000
            damage = 20+81*raw//1000 if severity else 0
            row = dict(pixel_id=3, tick=600, risk=50, health_before=100,
                       gate=gate, winning_faces=64, species_ticket=ticket,
                       category_roll=category, species=6, encounter_kind=7,
                       attack_roll=attack, escape_roll=escape, damage_roll=raw,
                       attack_threshold_bp=10000, escape_threshold_bp=5000,
                       damage=damage, outcome=(5 if damage==100 else 4) if severity else 3,
                       health_after=100-damage, injury_severity=severity,
                       severity_roll=severity, detail_roll=detail)
            row.update({f"animals_{i}":64 if i==6 else 0 for i in range(7)})
            replay(row, seed, "2")
            with self.assertRaisesRegex(ValueError, "dice or outcome mismatch"):
                replay(dict(row, severity_roll=(severity+1)%11), seed, "2")
            if severity:
                seen.add(severity)
            else:
                escaped = True
            if escaped and seen == set(range(1, 11)):
                break
        self.assertTrue(escaped)
        self.assertEqual(seen, set(range(1, 11)))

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
