"""Actual work versus independent cumulative counter fixtures."""
import csv
import unittest

from audit_economic_work import audit, transaction, METRICS, STOCKS
from audit_food_sites import SITE_FIELDS, BUILDING_FIELDS
from audit_food_stocks import FIELDS as FOOD_STOCK_FIELDS, STOCK as FOOD_STOCK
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

    def test_food_preservation_receipts_distinguish_versioned_scales(self):
        info = self.root / "run.meta"
        base = info.read_text()
        self.fields["food-work"] += ("fresh_expiry",)
        self.write(1, "food-work", [])
        for version, expected, wrong in (("1", 280, 282), ("2", 282, 280)):
            with self.subTest(version=version):
                info.write_text(base + f"unified_preservation_version={version}\n")
                self.write(0, "food-work", [dict(self.deposit, fresh_expiry=expected)])
                self.assertEqual(audit(self.root, 200)["reconciled_engine_totals"]["food_deposited"], 1)
                self.write(0, "food-work", [dict(self.deposit, fresh_expiry=wrong)])
                with self.assertRaisesRegex(ValueError, "deadline disagrees"):
                    audit(self.root, 200)

    def test_paid_drying_deadline_is_level_bound(self):
        info = self.root / "run.meta"
        base = info.read_text()
        self.fields["food-work"] += ("fresh_expiry", "dried_expiry")
        self.write(1, "food-work", [])
        info.write_text(base + "unified_preservation_version=3\n")
        for level in range(1, 6):
            drying = dict(self.deposit, task="start_drying", role_id=8,
                          retained_level=level, balance_after=0, pending_after=1,
                          fuel_before=2, fuel_after=1, fresh_expiry=0,
                          dried_expiry=40+60+3600+36*level)
            self.write(0, "food-work", [drying])
            self.assertEqual(audit(self.root, 200)["registered_role_tasks"], {"8": 1})
            for forged in (dict(drying, dried_expiry=drying["dried_expiry"]+1),
                           dict(drying, dried_expiry=0),
                           dict(drying, fresh_expiry=282)):
                self.write(0, "food-work", [forged])
                with self.assertRaisesRegex(ValueError, "deadline disagrees"):
                    audit(self.root, 200)
        self.write(0, "food-work", [dict(self.deposit, fresh_expiry=282, dried_expiry=3700)])
        with self.assertRaisesRegex(ValueError, "deadline disagrees"):
            audit(self.root, 200)

    def test_fractional_cooking_replays_across_segments(self):
        info = self.root / "run.meta"
        info.write_text(info.read_text()+"unified_preservation_version=3\ncooking_effect_version=1\n")
        self.fields["food-work"] += ("fresh_expiry", "dried_expiry",
                                     "cooking_credit_before", "cooking_credit_after")
        def meal(tick, before, after, relief):
            return dict(self.deposit, tick=tick, role_id=0, task="cook", recipient_id=3,
                        retained_level=5, food_before=0, food_after=0,
                        balance_before=0, balance_after=0, fuel_before=2, fuel_after=1,
                        hunger_before=12, hunger_after=12-relief, fresh_expiry=0, dried_expiry=0,
                        cooking_credit_before=before, cooking_credit_after=after)
        first = [meal(40, 0, 3000, 6), meal(60, 3000, 6000, 6)]
        second = [meal(140, 6000, 9000, 6), meal(160, 9000, 2000, 7)]
        def values(tick, meals):
            return [tick, *[meals if k in ("meals", "cooking_wood") else 0 for k in METRICS]]
        for i, records in enumerate((first, second)):
            self.write(i, "food-work", records)
            self.fixture.write(i, "years", ("tick", *METRICS),
                               [values(i*100, i*2), values((i+1)*100, (i+1)*2)])
        result = audit(self.root, 200)
        self.assertEqual(result["reconciled_engine_totals"]["meals"], 4)
        self.assertEqual(result["paid_cooking_effect"], {"extra_relief": 1, "fractional_credit": 2000})
        for forged in (dict(second[1], cooking_credit_before=8000),
                       dict(second[1], cooking_credit_after=1000),
                       dict(second[1], hunger_after=6)):
            self.write(1, "food-work", [second[0], forged])
            with self.assertRaisesRegex(ValueError, "fractional benefit"):
                audit(self.root, 200)

    def test_versioned_food_sites(self):
        with (self.root / "run.meta").open("a") as stream:
            stream.write("food_site_evidence_version=1\n")
        self.fields["food-work"] += SITE_FIELDS
        self.write(1, "food-work", [])
        self.fixture.write(0, "buildings", BUILDING_FIELDS,
                           [(20, "completed", 10, "Food store", 101, 10, 20, "complete"),
                            (30, "completed", 11, "Campfire", 103, 11, 30, "complete")])
        self.fixture.write(1, "buildings", BUILDING_FIELDS, [])
        row = dict(self.deposit, source_tile=102, workplace_tile=101,
                   workplace_building_id=10, reserve_building_id=10, reserve_tile=101)
        self.write(0, "food-work", [row])
        self.assertEqual(audit(self.root, 200)["reconciled_engine_totals"]["food_deposited"], 1)
        drying = dict(row, task="start_drying", role_id=8, workplace_tile=103,
                      workplace_building_id=11, balance_after=0, pending_after=1,
                      fuel_before=2, fuel_after=1)
        self.write(0, "food-work", [drying])
        self.assertEqual(audit(self.root, 200)["registered_role_tasks"], {"8": 1})
        for forged in (dict(drying, reserve_building_id=11),
                       dict(drying, reserve_tile=900), dict(drying, tick=25),
                       dict(drying, reserve_building_id=99)):
            self.write(0, "food-work", [forged])
            with self.assertRaises(ValueError):
                audit(self.root, 200)

    def test_independent_food_stock_boundaries(self):
        with (self.root / "run.meta").open("a") as stream:
            stream.write("food_site_evidence_version=1\nfood_stock_evidence_version=1\nfood_store_count=4\n")
        self.fields["food-work"] += SITE_FIELDS
        self.fixture.write(0, "buildings", BUILDING_FIELDS,
                           [(20, "completed", 10, "Food store", 101, 10, 20, "complete"),
                            (30, "completed", 11, "Food store", 103, 11, 30, "complete")])
        self.fixture.write(1, "buildings", BUILDING_FIELDS, [])
        row = dict(self.deposit, source_tile=102, workplace_tile=101,
                   workplace_building_id=10, reserve_building_id=10, reserve_tile=101)
        self.write(0, "food-work", [row])
        self.write(1, "food-work", [])
        zero = dict.fromkeys(FOOD_STOCK, 0)

        def snapshot(tick, credit_slot=0):
            records = []
            for i in range(4):
                state = dict(zero)
                if tick and i == credit_slot:
                    state.update(stored_food=1, food_deposited=1)
                records.append([tick, i, 10+i if tick and i < 2 else 0,
                                101+2*i if tick and i < 2 else 0,
                                *[state[k] for k in FOOD_STOCK]])
            return records

        def services(tick):
            state = dict(zero)
            if tick:
                state.update(stored_food=1, food_deposited=1)
            return [tick, *[state[k] for k in FOOD_STOCK]]

        for i in range(2):
            start, end = i*100, (i+1)*100
            self.fixture.write(i, "food-stocks", FOOD_STOCK_FIELDS,
                               snapshot(start)+snapshot(end))
            self.fixture.write(i, "services", ("tick", *FOOD_STOCK),
                               [services(start), services(end)])
        self.assertEqual(audit(self.root, 200)["reconciled_engine_totals"]["food_deposited"], 1)
        # Same global totals but the wrong physical store owns the portion.
        self.fixture.write(0, "food-stocks", FOOD_STOCK_FIELDS,
                           snapshot(0)+snapshot(100, 1))
        with self.assertRaisesRegex(ValueError, "wrong store"):
            audit(self.root, 200)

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
                   fuel_before=2, fuel_after=1, hunger_before=12, hunger_after=6,
                   food_before=0, food_after=0, balance_before=0, balance_after=0)
        _, role, totals = transaction("food-work", {k: str(v) for k,v in row.items()})
        self.assertEqual(role, 0)
        self.assertEqual(totals, {"meals": 1, "cooking_wood": 1})

    def test_food_tasks_reject_unrelated_stock_changes(self):
        cook = dict(self.deposit, task="cook", role_id=0, recipient_id=4,
                    fuel_before=2, fuel_after=1, hunger_before=12, hunger_after=6,
                    food_after=30, balance_after=0)
        drying = dict(self.deposit, task="start_drying", role_id=8,
                      fuel_before=2, fuel_after=1, pending_after=1, balance_after=0)
        cases = ((self.deposit, ("pending", "fuel", "hunger")),
                 (cook, ("food", "balance", "pending")),
                 (drying, ("balance", "hunger")))
        for row, forbidden in cases:
            transaction("food-work", {k: str(v) for k, v in row.items()})
            for field in forbidden:
                with self.subTest(task=row["task"], field=field):
                    forged = dict(row, **{field+"_after": row[field+"_after"]+1})
                    with self.assertRaisesRegex(ValueError, "Invalid resource transaction"):
                        transaction("food-work", {k: str(v) for k, v in forged.items()})

    def test_livestock_tasks_reject_unrelated_stock_changes(self):
        baseline = dict(actor_id=3, role_id=6, retained_level=1, community_id=7)
        for stock in STOCKS["livestock-work"]:
            baseline.update({stock+"_before": 10, stock+"_after": 10})
        cases = {"capture": {"herd": 1, "wild": -1},
                 "harvest": {"herd": -1, "meat": 2},
                 "supply_food": {"source_food": -2, "pen_food": 2},
                 "supply_water": {"source_water": -2, "pen_water": 2},
                 "store_fodder": {"source_food": -2, "fodder": 2}}
        for task, deltas in cases.items():
            row = dict(baseline, task=task, **{k+"_after": 10+v for k, v in deltas.items()})
            transaction("livestock-work", {k: str(v) for k, v in row.items()})
            for field in set(STOCKS["livestock-work"])-deltas.keys():
                with self.subTest(task=task, field=field):
                    forged = dict(row, **{field+"_after": 11})
                    with self.assertRaisesRegex(ValueError, "Invalid resource transaction"):
                        transaction("livestock-work", {k: str(v) for k, v in forged.items()})



class IndependentCouncilAuditTest(unittest.TestCase):
    def test_military_mandate_replay_and_term_loss(self):
        import tempfile
        from pathlib import Path
        from audit_food_council import boundary, initial, FIELDS, JURISDICTION_FIELDS, MANDATE_FIELDS
        fields = FIELDS + JURISDICTION_FIELDS + MANDATE_FIELDS
        origin = initial("3", True)
        state = {i: dict(row) for i, row in origin.items()}
        records = []
        def emit(tick, kind, slot):
            records.append((tick, kind, *(state[slot][key] for key in fields), slot))
        for slot in state:
            emit(0, "boundary", slot)
        state[0].update(chair_id=3, since=1, formed=1, store_id=1, field_mask=1)
        emit(1, "change", 0)
        state[0].update(mandate_since=2, mandate_last_decision=2)
        emit(2, "change", 0)
        state[0].update(chair_id=4, since=3, formed=2, ended=1, mandate_since=0)
        emit(3, "change", 0)
        for slot in state:
            emit(4, "boundary", slot)
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "seed-1.farm-work.csv").write_text("tick,actor_id,site_slot,task,role_id\n")
            def write():
                with (root / "seed-1.food-council.csv").open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(("tick", "event", *fields, "council_slot"))
                    writer.writerows(records)
            write()
            self.assertEqual(boundary(root, "seed-1", 0, 4, origin, "3", True), state)
            row = list(records[6])
            row[2 + fields.index("mandate_since")] = 2
            records[6] = tuple(row)
            write()
            with self.assertRaisesRegex(ValueError, "military mandate|Military mandate"):
                boundary(root, "seed-1", 0, 4, origin, "3", True)

    def test_parallel_councils_and_overlap_refusal(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from audit_food_council import boundary, initial, FIELDS, JURISDICTION_FIELDS

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            fields = FIELDS + JURISDICTION_FIELDS
            origin = initial("3")
            states = {i: dict(row) for i, row in origin.items()}
            events = []

            def emit(tick, kind, slot, state):
                events.append([tick, kind, *[state[k] for k in fields], slot])

            for slot, row in origin.items():
                emit(0, "boundary", slot, row)
            for i in range(2):
                states[i].update(chair_id=3+2*i, since=10, formed=1,
                                 store_id=1+i, field_mask=1 << i)
                emit(10, "change", i, states[i])
            for i in range(2):
                states[i].update(coordinated=1, last_work_tick=20,
                                 last_worker_id=4+2*i, last_work_chair_id=3+2*i,
                                 field_index=i, task_id=3, site_slot=10+i,
                                 last_work_store_id=1+i)
                emit(20, "change", i, states[i])
            for i, row in states.items():
                emit(30, "boundary", i, row)

            def write_events():
                with (root / "seed-1.food-council.csv").open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(("tick", "event", *fields, "council_slot"))
                    writer.writerows(events)

            with (root / "seed-1.farm-work.csv").open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(("tick", "actor_id", "site_slot", "task", "role_id"))
                writer.writerows([(20, 4, 10, "harvest", 4), (20, 6, 11, "harvest", 4)])
            write_events()
            self.assertEqual(boundary(root, "seed-1", 0, 30, origin, "3"), states)
            # Forge an overlapping membership while preserving local receipts
            # and each council's independent counter consistency.
            for row in events:
                if row[-1] == 1 and row[0] > 0:
                    row[2+fields.index("field_mask")] = 3
            write_events()
            with self.assertRaisesRegex(ValueError, "Overlapping council jurisdiction"):
                boundary(root, "seed-1", 0, 30, origin, "3")



class PolityMembershipAuditTest(unittest.TestCase):
    def test_actual_anchor_precedence_and_vacancy(self):
        from audit_polity_membership import derive

        def building(ident, kind, tile, store=0, field=0, manager=0, beds=(0, 0)):
            return {key: str(value) for key, value in dict(
                building_local_id=ident, building_kind=kind, tile=tile, stage="complete",
                manager_id=manager, condition_percent=100, occupied_beds=sum(bool(b) for b in beds),
                polity_store_index=store, polity_field_index=field,
                polity_bed_1=beds[0], polity_bed_2=beds[1]).items()}

        buildings = [building(1, "Food store", 102, store=1, manager=3),
                     building(2, "Prepared field", 103, field=1, manager=4),
                     building(3, "Food store", 140, store=2, manager=5),
                     building(4, "Shelter", 141, beds=(4, 6)),
                     building(5, "Shelter", 104, beds=(7, 1))]
        councils = {0: (1, 3, 1, 1), 1: (1, 0, 0, 0), 2: (0, 0, 0, 0), 3: (0, 0, 0, 0)}
        self.assertEqual(derive(buildings, councils),
                         {3: (1, 1, 1), 4: (1, 2, 2), 5: (3, 3, 1),
                          6: (3, 4, 3), 7: (1, 5, 3)})
        # Residence alone cannot be duplicated or used to fabricate members.
        buildings.append(building(6, "Shelter", 105, beds=(7, 0)))
        with self.assertRaisesRegex(ValueError, "Duplicate polity residence"):
            derive(buildings, councils)



class BilateralTradeAuditTest(unittest.TestCase):
    def test_actual_exchange_and_authority(self):
        from audit_food_barter import exchange
        receipt = dict(task="distribute", actor_id=4, community_id=7, tile=103,
                       food_before=50, water_before=4, barter_partner_id=6,
                       barter_partner_community=7, barter_destination=104,
                       barter_food_before=20, barter_food_after=24, barter_water_before=50,
                       barter_water_after=46, barter_units=4, trade_source_polity=1,
                       trade_destination_polity=2, trade_source_chair=3,
                       trade_destination_chair=6)
        encode = lambda r: {k: str(v) for k, v in r.items()}
        self.assertEqual(exchange(encode(receipt), -4, 4, 0), 4)
        for forged in (dict(receipt, trade_destination_polity=1),
                       dict(receipt, trade_destination_chair=5),
                       dict(receipt, trade_source_chair=4)):
            with self.assertRaises(ValueError):
                exchange(encode(forged), -4, 4, 0)



class PolityHistoryAuditTest(unittest.TestCase):
    def test_sparse_history_and_restart_refusal(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from audit_polity_membership import history_frames, MEMBERSHIP

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "seed-1.polity-membership.csv"
            marker = lambda tick, kind: (tick, kind, 0, 0, 0, 0)
            records = [marker(0, "boundary"), marker(10, "change"),
                       (10, "change", 3, 1, 1, 1),
                       marker(20, "change"), (20, "change", 3, 7, 8, 3),
                       marker(30, "boundary"), (30, "boundary", 3, 7, 8, 3)]

            def write():
                with path.open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(("tick", "event", "pixel_id", *MEMBERSHIP))
                    writer.writerows(records)

            write()
            frames = list(history_frames(root, "seed-1", 0, 30, {}))
            self.assertEqual(sum(frame[3] for frame in frames), 2)
            self.assertEqual(frames[-1][2], {3: (7, 8, 3)})
            with self.assertRaisesRegex(ValueError, "restart discontinuity"):
                list(history_frames(root, "seed-1", 0, 30, {4: (1, 1, 1)}))
            records[-1] = (30, "boundary", 3, 1, 1, 1)
            write()
            with self.assertRaisesRegex(ValueError, "Unrecorded polity membership change"):
                list(history_frames(root, "seed-1", 0, 30, {}))
