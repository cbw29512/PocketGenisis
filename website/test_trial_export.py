"""Verify device frame parsing without hardware or third-party packages."""
import unittest
from uuid import UUID
from website.trial_export import latest

WORLD = UUID("12345678-1234-4234-8234-123456789abc")


def row(ident, name, born, observed, cause=0, parents=(0, 0)):
    fields = ["PIXEL_V1", ident, name, born, observed, cause, *parents,
              3, 0, 90, 10, 20, 30, *([50, 40] * 5)]
    return ",".join(map(str, fields))


def frame():
    return [
        "PIXEL_FRAME_V1,43200,43,43200,2,1,1",
        row(1, "Aven", 0, 43200),
        row(2, "Mira", 0, 43200),
        row(3, "Tibias", 200, 40000, 3, (1, 2)),
        "PIXEL_DISCOVERY_V1,0,1,123,Fire",
        "PIXEL_FRAME_END_V1,43200",
    ]


class TrialExportTests(unittest.TestCase):
    def test_complete_frame(self):
        data = latest(frame(), WORLD)
        self.assertTrue(data["is_test"])
        self.assertFalse(data["history_complete"])
        self.assertEqual(len(data["people"]), 3)
        self.assertEqual(data["people"][2]["death_cause"], "Old age")
        self.assertEqual(data["people"][0]["technology_finds"], ["1"])
        self.assertIsNone(data["people"][0]["accomplishments"])
        self.assertEqual(data["people"][2]["attributes"]["intelligence"]["effective_score"], 40)

    def test_incomplete_newer_frame_rejects_previous(self):
        for suffix in (["TRIAL_AUTO_START seed=43"], ["PIXEL_FRAME_UNAVAILABLE_V1,45000,capacity"], frame()[:-1]):
            with self.subTest(suffix=suffix), self.assertRaises(ValueError):
                latest(frame() + suffix, WORLD)

    def test_duplicate_and_missing_records(self):
        for records in (frame()[:2] + [frame()[1]] + frame()[3:], frame()[:2] + frame()[3:]):
            with self.subTest(records=records), self.assertRaises(ValueError):
                latest(records, WORLD)

    def test_footer_mismatch(self):
        with self.assertRaises(ValueError):
            latest(frame()[:-1] + ["PIXEL_FRAME_END_V1,43201"], WORLD)


if __name__ == "__main__":
    unittest.main()
