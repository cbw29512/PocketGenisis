"""Independent verifier negative fixtures; no simulation state mutation."""
import logging
import unittest

from audit_spectrum_prefix import RATE_FIELDS, proposal, verify_event

LOG = logging.getLogger(__name__)


class SpectrumAuditTest(unittest.TestCase):
    def test_year_schedule_and_faces(self):
        for seed in (1, 2, 3, 42):
            for year in (1, 2, 100, 10000):
                row = proposal(seed, year, 43200)
                self.assertEqual(row, proposal(seed, year, 43200))
                self.assertTrue(1 <= row["face"] <= 1000)
                self.assertTrue((year - 1) * 43200 < row["tick"] <= year * 43200)
                self.assertEqual(bool(row["conditional_face"]),
                                 row["face"] <= 10 or row["face"] == 1000)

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
