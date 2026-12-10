"""Controlled fixtures for parenthood lifetime audit, including nonempty receipts."""
import csv
import tempfile
import unittest
from pathlib import Path

from personality_lifetime_audit import Audit, Person
from personality_replay import TAG, TRAITS, event_roll, resolve


def person_row(ident, tick, kind, person, health=100, cause=0):
    row = dict(tick=tick, pixel_id=ident, event=kind, health=health, death_cause=cause,
               birth_tick=person.birth, parent1=person.parents[0], parent2=person.parents[1],
               personality_sequence=person.sequence, personality_tick=person.last)
    row.update(zip(TRAITS, person.current))
    row.update(zip(("birth_" + t for t in TRAITS), person.natal))
    return row


def receipt(seed, parent, child, tick, person):
    event = TAG | child
    die = event_roll(seed, parent, event)
    after, trait, delta, applied = resolve(person.current, die)
    row = dict(tick=tick, pixel_id=parent, child_id=child, event_id=event,
               sequence=person.sequence+1, law_version=2, experience=6, impact=0,
               significance=50, roll_zero_based=die, trait=trait,
               requested_delta=delta, applied_delta=applied)
    row.update(zip(("before_" + t for t in TRAITS), person.current))
    row.update(zip(("after_" + t for t in TRAITS), after))
    return row, Person(person.natal, after, person.birth, person.parents,
                       person.sequence+1, tick)


def write(path, rows, fields=None):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields or list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


class LifetimeAuditTest(unittest.TestCase):
    def setUp(self):
        self.seed = 42
        natal = (50,) * 6
        self.founders = Person((0,) * 6, natal, 0, (0, 0))
        self.a = Person(natal, natal, 1, (1, 2))
        self.b = Person(natal, natal, 2, (1, 2))
        self.child = Person(natal, natal, 100, (3, 4))
        self.rows = [person_row(i, 0, "sample", self.founders) for i in (1, 2)]
        self.rows += [person_row(3, 1, "birth", self.a), person_row(4, 2, "birth", self.b)]
        self.rows += [person_row(5, 100, "birth", self.child)]
        ra, self.after_a = receipt(self.seed, 3, 5, 100, self.a)
        rb, self.after_b = receipt(self.seed, 4, 5, 100, self.b)
        self.receipts = [ra, rb]
        self.rows += self.samples(120)

    def samples(self, tick, alive=True):
        result = [person_row(i, tick, "sample", self.founders) for i in (1, 2)]
        if alive:
            result.append(person_row(3, tick, "sample", self.after_a))
        result += [person_row(4, tick, "sample", self.after_b),
                   person_row(5, tick, "sample", self.child)]
        return result

    def run_segment(self, audit, root, rows, events, start, end):
        prefix = root / f"segment-{start}-{end}"
        write(prefix.with_suffix(".pixels.csv"), rows)
        write(prefix.with_suffix(".personality-events.csv"), events, list(self.receipts[0]))
        audit.segment(prefix, start, end)

    def test_two_segments_and_death(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            audit = Audit(self.seed)
            self.run_segment(audit, root, self.rows, self.receipts, 0, 120)
            self.assertEqual(audit.receipts, 2)
            self.assertEqual(audit.live[3], self.after_a)
            rows = self.samples(120) + [person_row(3, 130, "death", self.after_a, 0, 2)]
            rows += self.samples(150, alive=False)
            self.run_segment(audit, root, rows, [], 120, 150)
            self.assertNotIn(3, audit.live)
            self.assertEqual(audit.receipts, 2)

    def test_missing_duplicate_and_wrong_die(self):
        with tempfile.TemporaryDirectory() as tmp:
            for events in (self.receipts[:1], [self.receipts[0]] * 2,
                           [dict(self.receipts[0], roll_zero_based=(self.receipts[0]["roll_zero_based"]+1)%100),
                            self.receipts[1]]):
                with self.assertRaises(ValueError):
                    self.run_segment(Audit(self.seed), Path(tmp), self.rows, events, 0, 120)

    def test_changed_snapshot_and_missing_birth(self):
        with tempfile.TemporaryDirectory() as tmp:
            rows = [dict(row) for row in self.rows]
            rows[-1]["curiosity"] = 99
            with self.assertRaises(ValueError):
                self.run_segment(Audit(self.seed), Path(tmp), rows, self.receipts, 0, 120)
            rows = [row for row in self.rows if not (row["pixel_id"] == 4 and row["event"] == "birth")]
            with self.assertRaises(ValueError):
                self.run_segment(Audit(self.seed), Path(tmp), rows, self.receipts, 0, 120)

    def test_fixed_dice_vectors(self):
        self.assertEqual(event_roll(42, 3, TAG | 5), 87)
        self.assertEqual(event_roll(42, 4, TAG | 5), 78)

    def test_actual_disaster_survivor_and_same_tick_parenthood(self):
        from audit_disaster import draw
        from audit_spectrum_prefix import proposal
        from personality_lifetime_audit import DISASTER_TAG, DISASTER_SIGNIFICANCE
        from personality_replay import resolve_disaster

        seed = next(s for s in range(1, 2000000)
                    if (p := proposal(s, 1, 43200))["family"] == 1 and p["severity"] == 3)
        tick = proposal(seed, 1, 43200)["tick"]
        survivor = next(i for i in range(3, 10000) if draw(seed, 1, i) >= 990)
        other = survivor + 1
        child = other + 1
        natal = (50,) * 6
        person = Person(natal, natal, 0, (1, 2))
        event = DISASTER_TAG | 1
        die = event_roll(seed, survivor, event)
        after, trait, delta, applied = resolve_disaster(natal, die, DISASTER_SIGNIFICANCE)
        disaster = dict(tick=tick, pixel_id=survivor, child_id=0, event_id=event,
                        sequence=1, law_version=2, experience=9, impact=2,
                        significance=DISASTER_SIGNIFICANCE, roll_zero_based=die,
                        trait=trait, requested_delta=delta, applied_delta=applied)
        disaster.update(zip(("before_" + t for t in TRAITS), natal))
        disaster.update(zip(("after_" + t for t in TRAITS), after))
        exposure = dict(tick=tick, pixel_id=survivor, x=1, y=1, protected=0,
                        roll=draw(seed, 1, survivor), health_before=100, health_after=100)
        protected = dict(exposure, pixel_id=other, x=0, y=0, protected=1, roll=1000)
        first = Person(natal, after, 0, (1, 2), 1, tick)
        birth = person_row(child, tick, "birth", Person(natal, natal, tick, (survivor, other)))
        ra, final_a = receipt(seed, survivor, child, tick, first)
        rb, final_b = receipt(seed, other, child, tick, person)

        def fresh():
            audit = Audit(seed, disaster=True)
            audit.live = {survivor: Person(natal, natal, 0, (1, 2)),
                          other: Person(natal, natal, 0, (1, 2))}
            audit.next_id = child
            return audit

        audit = fresh()
        audit.tick(tick, [birth], [disaster, ra, rb], disaster_rows=[exposure, protected])
        self.assertEqual(audit.live[survivor], final_a)
        self.assertEqual(audit.live[other], final_b)
        self.assertEqual(audit.receipts, 3)
        for events in ([ra, rb], [disaster, disaster, ra, rb],
                       [dict(disaster, significance=100), ra, rb]):
            with self.assertRaises(ValueError):
                fresh().tick(tick, [birth], events, disaster_rows=[exposure, protected])

    def test_late_hazard_preserves_parenthood_receipt(self):
        # A real parenthood event is replayed before the actual late
        # archive boundary. A death before delivery has no such receipt.
        for cause in (8, 9):
            with self.subTest(cause=cause):
                audit = Audit(self.seed, disaster=True)
                audit.live = {3: Person(self.a.natal, self.a.current, 1, (1, 2)),
                              4: Person(self.b.natal, self.b.current, 2, (1, 2))}
                audit.next_id = 5
                dead = person_row(3, 100, "death", self.after_a, 0, cause)
                birth = person_row(5, 100, "birth", self.child)
                audit.tick(100, [birth, dead], self.receipts)
                self.assertEqual(audit.receipts, 2)
                self.assertNotIn(3, audit.live)
                self.assertEqual(audit.live[4], self.after_b)
                for events in ([self.receipts[1]], self.receipts + self.receipts[:1]):
                    broken = Audit(self.seed, disaster=True)
                    broken.live = {3: Person(self.a.natal, self.a.current, 1, (1, 2)),
                                   4: Person(self.b.natal, self.b.current, 2, (1, 2))}
                    broken.next_id = 5
                    with self.assertRaises(ValueError):
                        broken.tick(100, [birth, dead], events)
        early = Audit(self.seed, disaster=True)
        early.live = {3: Person(self.a.natal, self.a.current, 1, (1, 2)),
                      4: Person(self.b.natal, self.b.current, 2, (1, 2))}
        early.next_id = 5
        early.tick(100, [person_row(5, 100, "birth", self.child),
                         person_row(3, 100, "death", self.a, 0, 6)],
                   [self.receipts[1]])
        self.assertEqual(early.receipts, 1)

    def test_war_replay_uncontested_survivor_and_tampering(self):
        from war_personality_replay import replay, resolve as war_resolve, LOCAL_TAG, WAR_BIT
        tick = 43200
        incident = LOCAL_TAG | 9
        event = incident | WAR_BIT
        summary = dict(tick=tick, event_id=event, incident_id=incident, aggressor=1,
                       defender=2, chair_id=3, compact=0, willingness_faces=50,
                       willingness_roll=1, gate_faces=2, gate_roll=1,
                       side_a=1, strength_a=10, side_b=2, strength_b=0,
                       roll_a=0, roll_b=0, tie_roll=0, winner=1, severity=5,
                       participants=1, wounded=0, dead=0, survived=1, deserted=0)
        before = (50,) * 6
        die = event_roll(self.seed, 3, event)
        after, trait, delta, applied = war_resolve(before, die, 50, False)
        row = dict(tick=tick, event_id=event, pixel_id=3, organization=1, term=1,
                   asset_id=7, grade=1, strength=10, condition=80, condition_after=79,
                   duty_before=5, duty_after=6, ration_food=1, ration_water=1,
                   ration_food_until=tick+10, ration_water_source_plus_one=1,
                   ration_water_burden=0, desertion_faces=0, desertion_roll=0,
                   deserted=0, winning_faces=0,
                   roll=0, severity=0, health_before=100, health_after=100, damage=0,
                   outcome=3, personality_sequence=1, personality_tick=tick,
                   personality_impact=0, personality_significance=50, personality_roll=die,
                   personality_trait=trait, requested_delta=delta, applied_delta=applied)
        row.update(zip(("before_" + t for t in TRAITS), before))
        row.update(zip(("after_" + t for t in TRAITS), after))
        # The fixture supplies a recorded source batch, not a fabricated
        # claim of actual government admission in the live simulation.
        def fresh():
            return {3: Person(before, before, 1, (1, 2))}
        for corrupt in (dict(row, personality_roll=(die+1)%100),
                        dict(row, damage=10), dict(row, organization=99),
                        dict(row, condition_after=80), dict(row, duty_after=5), dict(row, deserted=1),
                        dict(row, ration_food_until=tick), dict(row, ration_water=0)):
            people = fresh()
            with self.assertRaises(ValueError):
                replay(self.seed, tick, [summary], [corrupt], people, {})
            self.assertEqual(people[3].current, before)
            self.assertEqual(people[3].sequence, 0)
        people = fresh()
        self.assertEqual(replay(self.seed, tick, [summary], [row], people, {}),
                         (1, int(applied != 0)))
        self.assertEqual(people[3].current, after)
        self.assertEqual(people[3].sequence, 1)
        with self.assertRaises(ValueError):
            replay(self.seed, tick, [summary], [row], people, {})

    def test_all_d100_faces(self):
        baseline = (50,) * 6
        changes = [resolve(baseline, die) for die in range(100)]
        self.assertEqual(sum(c[3] == 0 for c in changes), 70)
        self.assertEqual(sum(c[3] > 0 for c in changes), 15)
        self.assertEqual(sum(c[3] < 0 for c in changes), 15)
        self.assertEqual(max(abs(c[3]) for c in changes), 2)


if __name__ == "__main__":
    unittest.main()
