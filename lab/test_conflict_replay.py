import csv
import os
from pathlib import Path
import tempfile
import unittest

from conflict_replay import FIELDS, allocation, replay
from audit_conflict_prefix import audit
from audit_conflict_pulses import audit_pulses, audit_pulse_stream, FIELDS as PULSE_FIELDS


class ConflictReplayTest(unittest.TestCase):
    def test_allocation_and_blocked_inputs(self):
        self.assertEqual(allocation([30]*3, [1]*3, [50]*6), [34, 33, 33])
        self.assertEqual(allocation([30]*3, [0, 1, 0], [50]*6), [0, 100, 0])
        self.assertEqual(allocation([30]*3, [0]*3, [50]*6), [0, 0, 0])
        self.assertGreater(allocation([30]*3, [1]*3, [50]*5+[0])[0],
                           allocation([30]*3, [1]*3, [50]*5+[100])[0])

    def test_v4_conditional_combat_magnitude(self):
        from conflict_replay import DOMAIN, RESPONSE_DOMAIN, bounded, next_word
        seen = set()
        missed = escalation_missed = False
        row = dict(tick=864000, event_id=1, actor_id=3, other_id=4, x=10, y=10,
                   resource=1, claimants=2, stock=1, actor_need=25, other_need=25,
                   actor_health=100, health_before=100, gate_faces=500,
                   escalation_faces=500, max_damage=100, peace_kind=0,
                   peace_mover=0, peace_destination_plus_one=0, peace_food_recipient=0,
                   peace_food_before=0, peace_food_after=0, peace_hunger_before=0,
                   peace_hunger_after=0)
        for name, values in (("base", [30]*3), ("actor_available", [0,0,1]),
                             ("other_available", [0,0,1]), ("actor_faces", [0,0,100]),
                             ("other_faces", [0,0,100]), ("actor_trait", [50]*6),
                             ("other_trait", [50]*6)):
            row.update({f"{name}_{i}": v for i, v in enumerate(values)})
        for seed in range(1, 10001):
            _, a = next_word(seed ^ DOMAIN)
            _, b = next_word(a ^ 3)
            _, c = next_word(b ^ 4)
            _, d = next_word(c ^ row["tick"])
            initial = d ^ 1
            _, gate = bounded(initial, 1000)
            receipt = dict(row, actor_admitted=1, other_admitted=1, gate_roll=gate,
                           actor_roll=100, other_roll=100, actor_choice=3, other_choice=3,
                           escalation_roll=1000, damage_roll=1000, damage=0,
                           health_after=100, disposition=1, severity_roll=0, detail_roll=0)
            if gate < 500:
                _, word = next_word(initial)
                state, escalation = bounded(word ^ RESPONSE_DOMAIN, 1000)
                receipt.update(actor_choice=2, other_choice=2, escalation_roll=escalation,
                               disposition=3)
                if escalation < 500:
                    state, tier = bounded(state, 10)
                    _, detail = bounded(state, 100)
                    raw = tier*100+detail
                    damage = 1+raw//10
                    receipt.update(severity_roll=tier+1, detail_roll=detail+1,
                                   damage_roll=raw, damage=damage, health_after=100-damage,
                                   disposition=5 if damage==100 else 4)
                    seen.add(tier+1)
                else:
                    escalation_missed = True
            else:
                missed = True
            replay(receipt, seed, "4")
            with self.assertRaisesRegex(ValueError, "Conflict replay mismatch"):
                replay(dict(receipt, severity_roll=(receipt["severity_roll"]+1)%11), seed, "4")
            with self.assertRaisesRegex(ValueError, "Conflict replay mismatch"):
                replay(dict(receipt, detail_roll=(receipt["detail_roll"]+1)%101), seed, "4")
            if missed and escalation_missed and seen == set(range(1, 11)):
                break
        self.assertTrue(missed and escalation_missed)
        self.assertEqual(seen, set(range(1, 11)))

    def test_v5_negotiated_water_receipt_and_actual_collection(self):
        from conflict_replay import (DOMAIN, bounded, next_word, PEACE_FIELDS,
                                     MEAL_FIELDS, MAGNITUDE_FIELDS, WATER_FIELDS)
        tick = 864000
        r = dict(tick=tick, actor_id=3, other_id=4, x=10, y=10,
                 event_id=tick*12000+2022, resource=1, claimants=2, stock=1,
                 actor_need=25, other_need=26, actor_health=100, health_before=100,
                 health_after=100, damage=0, gate_faces=500, escalation_faces=500, max_damage=100,
                 actor_admitted=1, other_admitted=1, actor_roll=100, other_roll=100,
                 actor_choice=1, other_choice=1, escalation_roll=1000, damage_roll=1000,
                 disposition=2, peace_kind=2, peace_mover=3, peace_destination_plus_one=1010,
                 peace_water_recipient=4, peace_water_before=1, peace_water_after=0,
                 peace_carried_before=0, peace_carried_after=1)
        r.update(dict.fromkeys(MEAL_FIELDS+MAGNITUDE_FIELDS,0))
        # Availability [0,1,0] is only a controlled forced-choice input;
        # the initial real D1000 gate must still succeed.
        for name, values in (("base",[30]*3),("actor_available",[0,1,0]),
                             ("other_available",[0,1,0]),("actor_faces",[0,100,0]),
                             ("other_faces",[0,100,0]),("actor_trait",[50]*6),
                             ("other_trait",[50]*6)):
            r.update({f"{name}_{i}":v for i,v in enumerate(values)})
        for seed in range(1,100):
            _, a = next_word(seed ^ DOMAIN)
            _, b = next_word(a ^ 3)
            _, c = next_word(b ^ 4)
            _, d = next_word(c ^ tick)
            _, gate = bounded(d ^ 1,1000)
            if gate < 500:
                r["gate_roll"] = gate
                break
        replay(r, seed, "5")
        for key in WATER_FIELDS:
            with self.assertRaisesRegex(ValueError,"water custody"):
                replay(dict(r, **{key:r[key]+1}),seed,"5")
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            fields=FIELDS+PEACE_FIELDS+MEAL_FIELDS+MAGNITUDE_FIELDS+WATER_FIELDS
            (root/"seed.conflicts.csv").write_text(",".join(fields)+"\n"+
                                                   ",".join(str(r[k]) for k in fields)+"\n")
            ledger=root/"seed.pollution.csv"
            header="tick,event,actor_id,provider_id,tile,water_before,water_after,exposure_selected\n"
            info=dict(conflict_runtime_version="5", accepted_seed=str(seed),
                      active_capacity="4096", map_width="100", map_height="60",
                      ticks_per_year="43200", conflict_interval="600",
                      conflict_gate_faces="500", conflict_escalation_faces="500",
                      conflict_max_damage="100")
            people=[dict(id=i,birth=1,initial=0,last=tick,dead=False,cause=0) for i in (3,4)]
            valid=f"{tick},4,4,4,1010,1,0,0\n"
            ledger.write_text(header+valid)
            self.assertEqual(audit(info,[(0,tick,root)],"seed",people)["negotiated_water_portions"],1)
            for bad in ("",valid.replace(",4,4,4,",",4,3,3,"),valid+valid):
                ledger.write_text(header+bad)
                with self.assertRaises(ValueError):
                    audit(info,[(0,tick,root)],"seed",people)

    def test_pulse_accounting(self):
        info = dict(conflict_observation_version="1", conflict_interval="600",
                    active_capacity="4096", map_width="100", map_height="60")
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            path = folder/"seed.conflict-pulses.csv"
            segments = [(0, 1200, folder)]
            valid = [(600, 3, 1, 2, 0, 0), (1200, 0, 0, 0, 1, 2)]
            def write(records):
                with path.open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(PULSE_FIELDS)
                    writer.writerows(records)
            write(valid)
            result = audit_pulses(info, segments, "seed", {1200: 1}, {1200: 2})
            self.assertEqual((result["pulses"], result["pre_contested_tiles"],
                              result["late_pairs"]), (2, 1, 1))
            for corrupt in (valid[:1], valid[::-1], valid+[valid[-1]],
                            [(600, 3, 1, 1, 0, 0), valid[1]],
                            [(600, 3, 0, 2, 0, 0), valid[1]],
                            [(600, 3, 1, 2, 0, 2), valid[1]],
                            [valid[0], (1200, 0, 0, 0, 0, 0)]):
                write(corrupt)
                with self.assertRaises(ValueError):
                    audit_pulses(info, segments, "seed", {1200: 1}, {1200: 2})

            write(valid)
            # Single-pass aggregate iterator, zero-pulse gaps, duplicates,
            # out-of-order and trailing aggregates must reconcile exactly.
            self.assertEqual(result, audit_pulse_stream(info, segments, "seed",
                                                       iter([(1200, 1, 2)])))
            for bad in ([(600, 1, 2), (1200, 1, 2)],
                        [(1200, 1, 2), (1200, 1, 2)],
                        [(1200, 1, 2), (600, 1, 2)],
                        [(1200, 1, 2), (1800, 1, 2)],
                        [(1200, 0, 0)], [(1200, 1, 1)], []):
                with self.subTest(bad=bad), self.assertRaises(ValueError):
                    audit_pulse_stream(info, segments, "seed", iter(bad))
            for invalid_segments in ([(600, 1200, folder)], segments+segments,
                                     [(0, 1200, folder), (1800, 2400, folder)]):
                with self.assertRaises(ValueError):
                    audit_pulses(info, invalid_segments, "seed", {1200: 1}, {1200: 2})
            with self.assertRaisesRegex(ValueError, "no matching scheduled pulse"):
                audit_pulses(info, segments, "seed", {1200: 1, 1800: 1}, {1200: 2, 1800: 2})
            with self.assertRaises(ValueError):
                audit_pulses(dict(info, map_width="0"), segments, "seed", {1200: 1}, {1200: 2})
            write([(600, 4, 2, 4, 0, 0), valid[1]])
            with self.assertRaisesRegex(ValueError, "Impossible"):
                audit_pulses(dict(info, map_width="1", map_height="1"), segments,
                             "seed", {1200: 1}, {1200: 2})

    def test_cpp_fixture_and_archive(self):
        location = os.environ.get("PG_CONFLICT_FIXTURE")
        if not location:
            self.skipTest("C++ fixture is generated by mortality workflow")
        prefix = Path(location)
        seed, tick, victim = map(int, Path(location+".fixture").read_text().split())
        with Path(location+".conflicts.csv").open(newline="") as stream:
            data = list(csv.DictReader(stream))
        self.assertEqual(len(data), 1)
        r = {k: int(data[0][k]) for k in FIELDS}
        self.assertEqual(replay(r, seed)["disposition"], 5)
        self.assertEqual(r["other_id"], victim)
        for key in ("gate_roll", "escalation_roll", "damage_roll", "actor_faces_2",
                    "other_faces_2", "damage", "health_after", "disposition"):
            with self.subTest(key=key):
                tampered = dict(r)
                tampered[key] += 1
                with self.assertRaises(ValueError):
                    replay(tampered, seed)
        info = dict(conflict_runtime_version="1", accepted_seed=str(seed),
                    active_capacity="4096", map_width="100", map_height="60", ticks_per_year="43200",
                    conflict_interval="600", conflict_gate_faces=str(r["gate_faces"]),
                    conflict_escalation_faces=str(r["escalation_faces"]),
                    conflict_max_damage=str(r["max_damage"]))
        people = [dict(id=ident, birth=1, initial=0, last=tick, dead=ident == victim,
                       cause=9 if ident == victim else 0)
                  for ident in (r["actor_id"], r["other_id"])]
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            path = folder/"seed.conflicts.csv"
            path.write_bytes(Path(location+".conflicts.csv").read_bytes())
            segments = [(0, tick, folder)]
            result = audit(info, segments, "seed", people)
            self.assertEqual((result["opportunities"], result["fatalities"]), (1, 1))
            # Exercise the actual C++ receipt through the streaming join.
            with (folder/"seed.conflict-pulses.csv").open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(PULSE_FIELDS)
                for at in range(600, tick+1, 600):
                    writer.writerow((at, 0, 0, 0, int(at == tick),
                                     r["claimants"] if at == tick else 0))
            streaming = audit(dict(info, conflict_observation_version="1"),
                              segments, "seed", people)
            self.assertEqual(streaming["pulse_coverage"]["pulses"], tick//600)
            self.assertEqual(streaming["pulse_coverage"]["late_claimants"], r["claimants"])
            self.assertEqual({k: v for k, v in streaming.items() if k != "pulse_coverage"},
                             result)
            # Same-tick death is permitted only for the actual fatal target.
            with self.assertRaisesRegex(ValueError, "died before late phase"):
                audit(info, segments, "seed", [dict(p, cause=0) for p in people])
            with self.assertRaisesRegex(ValueError, "Underage"):
                audit(info, segments, "seed", [dict(p, birth=tick-1) for p in people])
            with self.assertRaisesRegex(ValueError, "death archive"):
                audit(info, segments, "seed", [dict(p, dead=False) for p in people])
            with self.assertRaisesRegex(ValueError, "died before late phase"):
                audit(info, segments, "seed", [
                    dict(p, dead=True, cause=5) if p["id"] != victim else p for p in people])
            with path.open("a") as stream:
                stream.write(",".join(str(r[k]) for k in FIELDS)+"\n")
            with self.assertRaisesRegex(ValueError, "identity"):
                audit(info, segments, "seed", people)
