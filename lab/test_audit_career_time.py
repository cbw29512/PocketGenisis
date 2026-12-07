"""Reconciliation across a save boundary, multiple roles and death."""
import unittest

from audit_career_time import audit, COUNTERS, STAMP
from test_audit_career_positions import CareerPositionAuditTest as Fixture


class CareerTimeAuditTest(unittest.TestCase):
    def setUp(self):
        self.fixture = Fixture()
        self.fixture.setUp()
        self.addCleanup(self.fixture.doCleanups)
        self.root = self.fixture.root
        with (self.root / "run.meta").open("a") as stream:
            stream.write("career_work_time_version=1\nticks_per_year=100\n")
        self.fields = ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                       "initial_age_years", *COUNTERS, STAMP)
        self.first = [self.pixel(0, "creation", 3), *self.founders(0),
                      self.pixel(0, "sample", 3), *self.founders(100),
                      self.pixel(100, "sample", 3, store=1, last=40)]
        self.second = [*self.founders(100), self.pixel(100, "sample", 3, store=1, last=40),
                       self.pixel(175, "death", 3, farm=1, store=1, last=150),
                       *self.founders(200)]
        self.pixels(0, self.first)
        self.pixels(1, self.second)
        for i in range(2):
            for table in ("farm-work", "livestock-work", "food-work"):
                self.tasks(i, table, [])
        self.tasks(0, "food-work", [(40, 3, 7, "deposit")])
        self.tasks(1, "farm-work", [(150, 3, 4, "plant")])

    def pixel(self, tick, event, ident, farm=0, store=0, last=0):
        return (tick, event, ident, 0, 3 if event == "death" else 0,
                18 if ident == 3 else 0, farm, 0, 0, store, 0, last)

    def founders(self, tick):
        return [self.pixel(tick, "sample", i) for i in (1, 2)]

    def pixels(self, index, data):
        self.fixture.write(index, "pixels", self.fields, data)

    def tasks(self, index, table, data):
        self.fixture.write(index, table, ("tick", "actor_id", "role_id", "task"), data)

    def test_exact_replay(self):
        result = audit(self.root, 200)
        self.assertEqual(result["paid_ticks"], {"4":1,"5":0,"6":0,"7":1,"8":0})
        self.assertEqual(result["archived_paid_ticks"]["7"], 1)
        self.assertEqual(result["living_mortals"], 0)

    def test_missing_work(self):
        self.tasks(1, "farm-work", [])
        with self.assertRaisesRegex(ValueError, "counter mismatch"):
            audit(self.root, 200)

    def test_double_credit(self):
        self.tasks(1, "food-work", [(150, 3, 7, "deposit")])
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            audit(self.root, 200)

    def test_wrong_identity(self):
        self.tasks(1, "farm-work", [(150, 4, 4, "plant")])
        with self.assertRaisesRegex(ValueError, "before origin"):
            audit(self.root, 200)

    def test_work_after_death(self):
        self.tasks(1, "farm-work", [(150, 3, 4, "plant"), (180, 3, 4, "plant")])
        with self.assertRaisesRegex(ValueError, "after death"):
            audit(self.root, 200)

    def test_missing_boundary(self):
        self.pixels(1, self.second[2:])
        with self.assertRaisesRegex(ValueError, "Missing initial career snapshot"):
            audit(self.root, 200)
