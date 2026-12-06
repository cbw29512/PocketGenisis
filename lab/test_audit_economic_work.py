"""Actual work versus independent cumulative counter fixtures."""
import csv
import unittest

from audit_economic_work import audit, transaction, METRICS, STOCKS
from test_audit_career_positions import CareerPositionAuditTest


class EconomicWorkAuditTest(unittest.TestCase):
    def setUp(self):
        # Reuse the committed two-segment fixture and its cleanup.
        self.fixture = CareerPositionAuditTest()
        self.fixture.setUp()
        self.addCleanup(self.fixture.doCleanups)
        self.root = self.fixture.root
        self.fields = {}
        for table, stock in STOCKS.items():
            fields = ("tick", "actor_id", "role_id", "task", "retained_level", "community_id")
            fields += tuple(f"{k}_{side}" for k in stock for side in ("before", "after"))
            fields += ("actor_knows", "lesson_mask") if table == "farm-work" else ()
            fields += ("recipient_id",) if table == "food-work" else ()
            self.fields[table] = fields
            for i in range(2):
                self.write(i, table, [])
        self.deposit = dict(tick=40, actor_id=3, role_id=7, task="deposit",
                            retained_level=1, community_id=7, food_before=30, food_after=29,
                            balance_before=0, balance_after=1, pending_before=0, pending_after=0,
                            fuel_before=0, fuel_after=0, hunger_before=0, hunger_after=0,
                            recipient_id=0)
        self.write(0, "food-work", [self.deposit])
        self.counters(0, 0, 1)
        self.counters(1, 1, 1)

    def write(self, index, table, records):
        self.fixture.write(index, table, self.fields[table],
                           [[r[k] for k in self.fields[table]] for r in records])

    def counters(self, i, before, after):
        def values(tick, deposited):
            return [tick, *[deposited if k == "food_deposited" else 0 for k in METRICS]]
        self.fixture.write(i, "years", ("tick", *METRICS),
                           [values(i*100, before), values((i+1)*100, after)])

    def test_reconcile(self):
        result = audit(self.root, 200)
        self.assertEqual(result["registered_role_tasks"], {"7": 1})
        self.assertEqual(result["reconciled_engine_totals"]["food_deposited"], 1)

    def test_missing_receipt(self):
        self.write(0, "food-work", [])
        with self.assertRaisesRegex(ValueError, "do not reconcile"):
            audit(self.root, 200)

    def test_forged_output(self):
        self.write(0, "food-work", [dict(self.deposit, food_after=30)])
        with self.assertRaisesRegex(ValueError, "Invalid resource transaction"):
            audit(self.root, 200)

    def test_wrong_role(self):
        self.write(0, "food-work", [dict(self.deposit, role_id=8)])
        with self.assertRaisesRegex(ValueError, "Invalid work attribution"):
            audit(self.root, 200)

    def test_discontinuous_counter(self):
        self.counters(1, 0, 0)
        with self.assertRaisesRegex(ValueError, "do not reconcile"):
            audit(self.root, 200)

    def test_cook_is_not_job(self):
        row = dict(self.deposit, task="cook", role_id=0, recipient_id=4,
                   fuel_before=2, fuel_after=1, hunger_before=12, hunger_after=6)
        _, role, totals = transaction("food-work", {k: str(v) for k,v in row.items()})
        self.assertEqual(role, 0)
        self.assertEqual(totals, {"meals": 1, "cooking_wood": 1})
