"""Exercise extinction-only Genesis and biological parenthood in one replay."""
import unittest

from personality_lifetime_audit import Audit, Person
from test_observatory_personality_audit import person_row, receipt


class GenesisPersonalityAuditTest(unittest.TestCase):
    @staticmethod
    def creation(first, tick, generation):
        person = Person((50,)*6, (50,)*6, tick, (1, 2), generation=first, initial_age=18)
        rows = [dict(person_row(i, tick, "creation", person), genesis_generation_id=first,
                     initial_age_years=18) for i in range(first, first+20)]
        event = dict(tick=tick, generation_id=first, generation_number=generation,
                     created=20, reason="initial_genesis" if tick == 0 else "extinction_recovery")
        return rows, [event]

    def test_initial_birth_extinction_and_recovery(self):
        audit = Audit(42, genesis=True)
        rows, events = self.creation(3, 0, 1)
        audit.tick(0, rows, [], events)
        self.assertEqual((len(audit.live), audit.generations, audit.receipts), (20, 1, 0))
        child = Person((50,)*6, (50,)*6, 40000, (3, 4))
        birth = dict(person_row(23, 40000, "birth", child), genesis_generation_id=0, initial_age_years=0)
        receipts = [receipt(42, parent, 23, 40000, audit.live[parent])[0] for parent in (3, 4)]
        audit.tick(40000, [birth], receipts)
        self.assertEqual(audit.receipts, 2)
        deaths = [dict(person_row(i, 50000, "death", p, 0, 2),
                       genesis_generation_id=p.generation, initial_age_years=p.initial_age)
                  for i, p in audit.live.items()]
        rows, events = self.creation(24, 50000, 2)
        audit.tick(50000, rows + deaths, [], events)
        self.assertEqual((audit.next_id, len(audit.live), audit.generations, audit.receipts), (44, 20, 2, 2))

    def test_reject_partial_duplicate_early_or_unreceipted_creation(self):
        for mutation in ("partial", "missing", "early", "wrong_id", "wrong_age"):
            with self.subTest(mutation=mutation):
                audit = Audit(42, genesis=True)
                rows, events = self.creation(3, 0, 1)
                if mutation == "partial":
                    rows.pop()
                elif mutation == "missing":
                    events.clear()
                elif mutation == "wrong_id":
                    events[0]["generation_id"] = 4
                elif mutation == "wrong_age":
                    rows[0]["initial_age_years"] = 17
                else:
                    audit.tick(0, rows, [], events)
                    rows, events = self.creation(23, 1, 2)
                with self.assertRaises(ValueError):
                    audit.tick(1 if mutation == "early" else 0, rows, [], events)


if __name__ == "__main__":
    unittest.main()
