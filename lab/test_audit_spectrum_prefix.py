"""Independent verifier negative fixtures; no simulation state mutation."""
import logging
import unittest

from audit_spectrum_prefix import RATE_FIELDS, proposal, verify_event, verify_tiles

LOG = logging.getLogger(__name__)


class SpectrumAuditTest(unittest.TestCase):
    def test_clipped_footprint_and_eden_conservation(self):
        # Corner: six in-bounds tiles. Odd stocks exercise rounding.
        tiles = [0, 1, 2, 5, 6, 10]
        rows = [dict(tile=str(tile), protected=str(int(tile == 0)),
                     food_before="9", food_after="9" if tile == 0 else "5",
                     wood_before="7", wood_after="7" if tile == 0 else "4")
                for tile in tiles]
        verify_tiles(rows, 0, 5, 5, 0, 20, 15)
        with self.assertRaisesRegex(ValueError, "footprint"):
            verify_tiles(rows[:-1], 0, 5, 5, 0, 20, 15)
        with self.assertRaisesRegex(ValueError, "aggregate"):
            verify_tiles(rows, 0, 5, 5, 0, 21, 15)
        corrupted = [dict(row) for row in rows]
        corrupted[0]["food_after"] = "5"
        with self.assertRaisesRegex(ValueError, "debit"):
            verify_tiles(corrupted, 0, 5, 5, 0, 20, 15)
        corrupted[0]["protected"] = "0"
        with self.assertRaisesRegex(ValueError, "sanctuary"):
            verify_tiles(corrupted, 0, 5, 5, 0, 20, 15)

    def test_regional_and_global_impact_geometry(self):
        from audit_spectrum_prefix import footprint_tiles
        for severity, tiles in ((2, [y*13+x for y in range(10, 12) for x in range(10, 13)]),
                                (3, list(range(13*12)))):
            with self.subTest(severity=severity):
                self.assertEqual(list(footprint_tiles(13*11+12, 13, 12, severity)), tiles)
                eden = tiles[0]
                rows = [dict(tile=str(t), protected=str(int(t == eden)),
                             food_before="9", food_after="9" if t == eden else "5",
                             wood_before="7", wood_after="7" if t == eden else "4")
                        for t in tiles]
                verify_tiles(rows, 13*11+12, 13, 12, eden,
                             4*(len(tiles)-1), 3*(len(tiles)-1), severity)
                with self.assertRaisesRegex(ValueError, "footprint"):
                    verify_tiles(rows[:-1], 13*11+12, 13, 12, eden, 0, 0, severity)
                with self.assertRaisesRegex(ValueError, "sanctuary"):
                    verify_tiles([dict(rows[0], protected="0"), *rows[1:]],
                                 13*11+12, 13, 12, eden, 0, 0, severity)

    def test_actual_environmental_debits(self):
        from audit_spectrum_environment import verify_forage, verify_shelters
        rows = [dict(tile="0", forage_before="9", forage_after="9"),
                dict(tile="1", forage_before="9", forage_after="5")]
        self.assertEqual(verify_forage(rows, 0), 4)
        with self.assertRaisesRegex(ValueError, "forage debit"):
            verify_forage([dict(rows[0], forage_after="5"), rows[1]], 0)
        hut = dict(tick="10", slot="2", building_id="3", tile="1", before="81",
                   after="41", wear_before="20", wear_after="60")
        self.assertEqual(verify_shelters([hut], [(2, 3, 1)], 10), 40)
        with self.assertRaisesRegex(ValueError, "foreign impact shelter"):
            verify_shelters([], [(2, 3, 1)], 10)
        with self.assertRaisesRegex(ValueError, "condition debit"):
            verify_shelters([dict(hut, wear_after="59")], [(2, 3, 1)], 10)

    def test_disaster_seeded_receipts(self):
        from audit_disaster import draw, verify
        seed = 42
        actor = next(i for i in range(3, 100) if draw(seed, 1, i) < 990)
        row = dict(tick="60", pixel_id=str(actor), x="1", y="1",
                   protected="0", roll=str(draw(seed, 1, actor)),
                   health_before="80", health_after="0")
        self.assertEqual(verify([row], seed, {60: 1}, 0, 10, 10), (1, {(60, actor)}))
        with self.assertRaisesRegex(ValueError, "consequence"):
            verify([dict(row, health_after="80")], seed, {60: 1}, 0, 10, 10)
        with self.assertRaisesRegex(ValueError, "protection"):
            verify([row], seed, {60: 1}, 11, 10, 10)

    def test_disaster_cohort_requires_survivor_receipts(self):
        from audit_disaster import cohort
        def person(actor, tick, kind, cause=0):
            return dict(pixel_id=str(actor), tick=str(tick), event=kind, death_cause=str(cause),
                        birth_tick="0", initial_age_years="18", parent1="1", parent2="2")
        people = [person(3, 0, "sample"), person(4, 0, "sample"),
                  person(3, 60, "death", 11), person(4, 100, "sample")]
        receipts = [dict(pixel_id=str(i), tick="60", x="1", y="1", protected="0")
                    for i in (3, 4)]
        cohort(people, receipts, {60: 1}, 0, 10, 10, 100, 0)
        with self.assertRaisesRegex(ValueError, "cohort incomplete"):
            cohort(people, receipts[:1], {60: 1}, 0, 10, 10, 100, 0)
        with self.assertRaisesRegex(ValueError, "protection"):
            cohort(people, [dict(receipts[0], protected="1"), receipts[1]],
                   {60: 1}, 0, 10, 10, 100, 0)

    def test_disaster_census_rejects_duplicate_lifecycle_rows(self):
        from audit_disaster import cohort
        def person(actor, tick, kind, cause=0):
            return dict(pixel_id=str(actor), tick=str(tick), event=kind,
                        death_cause=str(cause), birth_tick="0",
                        initial_age_years="18", parent1="1", parent2="2")
        starting = person(3, 0, "sample")
        receipt = dict(pixel_id="3", tick="60", x="1", y="1", protected="0")
        death = person(3, 60, "death", 11)
        for people in ([starting, starting, death],
                       [starting, death, death]):
            with self.subTest(people=people), self.assertRaisesRegex(
                    ValueError, "Duplicate disaster census"):
                cohort(people, [receipt], {60: 1}, 0, 10, 10, 100, 0)

    def test_disaster_segment_streams_archive_and_census_together(self):
        import csv
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from audit_disaster import FIELDS, draw, segment

        seed = 42
        actor = next(i for i in range(3, 100) if draw(seed, 1, i) < 990)
        receipt = dict(zip(FIELDS, (60, actor, 1, 1, 0, draw(seed, 1, actor), 80, 0)))
        sample = dict(tick=0, pixel_id=actor, event="sample", death_cause=0,
                      health=80, birth_tick=0, initial_age_years=18, parent1=1, parent2=2)
        death = dict(sample, tick=60, event="death", death_cause=11, health=0)
        with TemporaryDirectory() as directory:
            root = Path(directory)
            def write(name, fields, rows):
                with (root / name).open("w", newline="", encoding="utf-8") as stream:
                    writer = csv.DictWriter(stream, fieldnames=fields)
                    writer.writeheader()
                    writer.writerows(rows)
            write("seed.disaster.csv", FIELDS, [receipt])
            write("seed.pixels.csv", list(sample), [sample, death])
            self.assertEqual(segment(root, "seed", seed, {60: 1}, 0, 10, 10, 100), (1, 1))
            write("seed.disaster.csv", FIELDS, [])
            with self.assertRaisesRegex(ValueError, "archive fatalities disagree"):
                segment(root, "seed", seed, {}, 0, 10, 10, 100)

    def test_year_schedule_and_faces(self):
        for seed in (1, 2, 3, 42):
            for year in (1, 2, 100, 10000):
                row = proposal(seed, year, 43200)
                self.assertEqual(row, proposal(seed, year, 43200))
                self.assertTrue(1 <= row["face"] <= 1000)
                self.assertTrue((year - 1) * 43200 < row["tick"] <= year * 43200)
                self.assertEqual(bool(row["conditional_face"]),
                                 row["face"] <= 10 or row["face"] == 1000)

    def test_d10_activation_and_magnitude(self):
        from audit_spectrum_prefix import CATASTROPHIC_RATES, impact_percent, footprint_tiles
        observed = set()
        for year in range(1, 20000):
            p = proposal(42, year, 43200, "4")
            legacy = proposal(42, year, 43200)
            self.assertEqual((p["face"], p["tick"]), (legacy["face"], legacy["tick"]))
            if p["face"] <= 10:
                if p["conditional_face"] == 10:
                    self.assertIn(p["severity_face"], range(1, 11))
                    self.assertEqual(p["severity"], p["severity_face"])
                else:
                    self.assertEqual((p["severity"], p["severity_face"]), (0, 0))
            elif p["face"] <= 100 or p["face"] >= 901:
                self.assertEqual(p["severity"], p["conditional_face"])
                self.assertEqual(p["severity_face"], 0)
                observed.add(p["severity"])
            else:
                self.assertEqual((p["severity"], p["conditional_face"], p["severity_face"]), (0, 0, 0))
        self.assertEqual(observed, set(range(1, 11)))
        for level in range(1, 11):
            rates = {k: str(CATASTROPHIC_RATES[6].get(k, 100)) for k in RATE_FIELDS}
            definition = dict(band="catastrophic", title="fixture", proposal_status="mapped_candidate",
                              candidate_duration_years="1", **rates)
            expected = dict(year=1, tick=100, face=6, conditional_face=10,
                            severity=level, family=6, band="catastrophic", severity_face=level)
            actual = {k: str(100+(int(v)-100)*level//5) for k, v in rates.items()}
            row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                       status="mapped_rate", effect_policy_version="4", duration_years="1",
                       expires_tick=str(100+43200), **actual)
            self.assertEqual(verify_event(row, expected, definition, 43200, policy="4"), "mapped_rate")
            self.assertEqual(impact_percent(level, True), 5*level)
            tiles = list(footprint_tiles(0, 20, 20, level, True))
            self.assertEqual(len(tiles), 6 if level<5 else 100 if level<10 else 400)
            with self.assertRaises(ValueError):
                verify_event(dict(row, food_percent="0"), expected, definition, 43200, policy="4")
        for gate in range(1, 10):
            expected = dict(year=1, tick=100, face=6, conditional_face=gate,
                            severity=0, family=6, band="catastrophic", severity_face=0)
            row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                       status="catastrophic_show", effect_policy_version="4", duration_years="0",
                       expires_tick="0", **dict.fromkeys(RATE_FIELDS, "100"))
            self.assertEqual(verify_event(row, expected, definition, 43200, policy="4"),
                             "catastrophic_show")
            with self.assertRaises(ValueError):
                verify_event(dict(row, food_percent="95"), expected, definition, 43200, policy="4")

    def test_v9_actual_catalog_owners_and_forest_recovery(self):
        from audit_spectrum_prefix import verify_catastrophic_catalog
        for face in (1, 4, 5, 8):
            definition = dict(proposal_status="mapped_candidate",
                              candidate_duration_years="0", **dict.fromkeys(RATE_FIELDS, "100"))
            verify_catastrophic_catalog(definition, face, "9")
            with self.assertRaisesRegex(ValueError, "rate contract"):
                verify_catastrophic_catalog(dict(definition, proposal_status="reserved"), face, "9")
        for face in range(18, 94, 15):
            definition = dict(band="adverse", title="fixture", proposal_status="mapped_candidate",
                              candidate_duration_years="1", **dict.fromkeys(RATE_FIELDS, "100"))
            definition["wood_percent"] = "95"
            for magnitude in range(1, 11):
                expected = dict(year=1, tick=100, face=face, conditional_face=magnitude,
                                severity=magnitude, family=11, band="adverse", severity_face=0)
                row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                           status="mapped_rate", effect_policy_version="9", duration_years="1",
                           expires_tick="43300", **dict.fromkeys(RATE_FIELDS, "100"))
                row["wood_percent"] = str(100-magnitude)
                self.assertEqual(verify_event(row, expected, definition, 43200, policy="9"), "mapped_rate")
                with self.assertRaises(ValueError):
                    verify_event(dict(row, wood_percent="100"), expected, definition, 43200, policy="9")

    def test_collapse_trade_rejects_affected_either_side(self):
        from audit_civilization_collapse import validate_trade
        windows = [(100, 43300, 0, 1)]
        stores = {1: 0, 2: 5999, 3: 5998}
        for source, destination in ((1, 2), (2, 1)):
            validate_trade(windows, 99, stores, source, destination, 100)
            validate_trade(windows, 43300, stores, source, destination, 100)
            with self.assertRaisesRegex(ValueError, "Trade during civilization collapse"):
                validate_trade(windows, 100, stores, source, destination, 100)
        validate_trade(windows, 100, stores, 2, 3, 100)

    def test_v8_civilization_collapse(self):
        from audit_civilization_collapse import blocked, validate_frame
        for gate in range(1, 11):
            for level in (range(1, 11) if gate == 10 else (0,)):
                definition = dict(band="catastrophic", title="fixture", proposal_status="mapped_candidate",
                                  candidate_duration_years="1", **dict.fromkeys(RATE_FIELDS, "100"))
                expected = dict(year=1, tick=100, face=10, conditional_face=gate,
                                severity=level, family=10, band="catastrophic", severity_face=level)
                status = "mapped_collapse" if level else "catastrophic_show"
                row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                           status=status, effect_policy_version="8", duration_years="1" if level else "0",
                           expires_tick=str(43300 if level else 0), **dict.fromkeys(RATE_FIELDS, "100"))
                self.assertEqual(verify_event(row, expected, definition, 43200, policy="8"), status)
                if level:
                    windows = [(100, 43300, 0, level)]
                    self.assertFalse(blocked(windows, 99, 0, 100))
                    self.assertFalse(blocked(windows, 43300, 0, 100))
                    self.assertTrue(blocked(windows, 100, 0, 100))
                    self.assertEqual(blocked(windows, 100, 5999, 100), level == 10)
                    with self.assertRaisesRegex(ValueError, "Active council"):
                        validate_frame(windows, 100, {1: 0}, {0: (3, 1)}, 100)
                    validate_frame(windows, 100, {1: 0}, {0: (0, 0)}, 100)
                    validate_frame(windows, 43300, {1: 0}, {0: (3, 1)}, 100)

    def test_v7_geological_stock_activation(self):
        definition = dict(band="catastrophic", title="fixture", proposal_status="reserved",
                          candidate_duration_years="0", **dict.fromkeys(RATE_FIELDS, "100"))
        for activation in range(1,11):
            for level in (range(1,11) if activation == 10 else (0,)):
                expected = dict(year=1, tick=100, face=8, conditional_face=activation,
                                severity=level, family=8, band="catastrophic", severity_face=level)
                status = "mapped_stock" if level else "catastrophic_show"
                row = dict({k: str(v) for k,v in expected.items()}, title="fixture",
                           status=status, effect_policy_version="7", duration_years="0",
                           expires_tick="0", **dict.fromkeys(RATE_FIELDS, "100"))
                self.assertEqual(verify_event(row, expected, definition, 43200, True, True, True, "7"), status)
                with self.assertRaises(ValueError):
                    verify_event(dict(row, status="mapped_disaster"), expected, definition, 43200, True, True, True, "7")

    def test_v6_annual_disease_activation(self):
        for face in (4, 5):
            definition = dict(band="catastrophic", title="fixture", proposal_status="reserved",
                              candidate_duration_years="0", **dict.fromkeys(RATE_FIELDS, "100"))
            for gate in range(1, 11):
                for level in (range(1, 11) if gate == 10 else (0,)):
                    expected = dict(year=1, tick=100, face=face, conditional_face=gate,
                                    severity=level, family=face, band="catastrophic", severity_face=level)
                    status = "mapped_disease" if level else "catastrophic_show"
                    row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                               status=status, effect_policy_version="6", duration_years="0",
                               expires_tick="0", **dict.fromkeys(RATE_FIELDS, "100"))
                    self.assertEqual(verify_event(row, expected, definition, 43200, policy="6"), status)
                    with self.assertRaises(ValueError):
                        verify_event(dict(row, status="mapped_rate"), expected, definition, 43200, policy="6")

    def test_v5_drought_and_natural_harvest_magnitudes(self):
        for face in (*range(19, 95, 15), 990):
            for magnitude in range(1, 11):
                adverse = face != 990
                rates = dict.fromkeys(RATE_FIELDS, "100")
                rates["food_percent"] = "95" if adverse else "105"
                if adverse:
                    rates["water_percent"] = "95"
                band = "adverse" if adverse else "extraordinary"
                definition = dict(band=band, title="fixture",
                                  proposal_status="mapped_candidate",
                                  candidate_duration_years="1", **rates)
                expected = dict(year=1, tick=100, face=face,
                                conditional_face=magnitude, severity=magnitude,
                                family=11 if adverse else 14, band=band, severity_face=0)
                actual = {k: str(100+(int(v)-100)*magnitude//5) for k,v in rates.items()}
                row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                           status="mapped_rate", effect_policy_version="5", duration_years="1",
                           expires_tick=str(100+43200), **actual)
                self.assertEqual(verify_event(row, expected, definition, 43200, policy="5"), "mapped_rate")
                with self.assertRaisesRegex(ValueError, "rate contract"):
                    verify_event(row, expected, definition, 43200, policy="4")
                with self.assertRaises(ValueError):
                    verify_event(dict(row, food_percent="100"), expected, definition, 43200, policy="5")

    def test_partial_catastrophic_rate_contract(self):
        from audit_spectrum_prefix import CATASTROPHIC_RATES
        for face, changes in CATASTROPHIC_RATES.items():
            expected = dict(year=1, tick=100, face=face, conditional_face=5,
                            severity=3, family=face, band="catastrophic")
            rates = {k: str(changes.get(k, 100)) for k in RATE_FIELDS}
            definition = dict(band="catastrophic", title="fixture",
                              proposal_status="mapped_candidate",
                              candidate_duration_years="1", **rates)
            row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                       status="mapped_rate", effect_policy_version="3", duration_years="1",
                       expires_tick=str(100+43200), **rates)
            self.assertEqual(verify_event(row, expected, definition, 43200, policy="3"),
                             "mapped_rate")
            with self.assertRaisesRegex(ValueError, "rate contract"):
                verify_event(row, expected, definition, 43200)
            with self.assertRaisesRegex(ValueError, "rate contract"):
                verify_event(dict(row, food_percent="0"), expected,
                             dict(definition, food_percent="0"), 43200, policy="3")

    def test_reserved_receipt_rejects_fabricated_effects(self):
        # Find a real deterministic reserved catastrophe rather than guessing a die.
        expected = next(p for seed in range(1, 10000)
                        if (p := proposal(seed, 1, 43200))["face"] <= 10)
        definition = dict(band="catastrophic", title="fixture", proposal_status="reserved",
                          candidate_duration_years="0", **dict.fromkeys(RATE_FIELDS, "100"))
        row = dict({k: str(v) for k, v in expected.items()}, title="fixture",
                   status="reserved_no_effect", effect_policy_version="2",
                   duration_years="0", expires_tick="0", **dict.fromkeys(RATE_FIELDS, "100"))
        self.assertEqual(verify_event(row, expected, definition, 43200), "reserved_no_effect")
        for patch in ({"face": "1001"}, {"tick": "0"}, {"status": "mapped_rate"},
                      {"conditional_face": "0"}, {"food_percent": "105"},
                      {"expires_tick": "1"}):
            with self.subTest(patch=patch), self.assertRaises(ValueError):
                verify_event(dict(row, **patch), expected, definition, 43200)
        forged = dict(definition, food_percent="105")
        with self.assertRaises(ValueError):
            verify_event(dict(row, food_percent="105"), expected, forged, 43200)


if __name__ == "__main__":
    try:
        unittest.main()
    except Exception:
        LOG.exception("Spectrum audit regression failed")
        raise
