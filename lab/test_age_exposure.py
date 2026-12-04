"""Mortality calibration denominator regressions."""
import tempfile
import unittest
from pathlib import Path

from lab.report_demographics import report


class AgeExposureTests(unittest.TestCase):
    def test_age_exposure_censoring_and_ambiguous_deliveries(self):
        from lab.age_exposure import summarize_age_exposure
        people = [
            {"id": 1, "birth": 0, "last": 60, "dead": False, "live_birth": False},
            {"id": 3, "birth": 0, "last": 5, "dead": True, "live_birth": True, "cause": "2"},
            {"id": 4, "birth": 0, "last": 60, "dead": False, "live_birth": True},
            {"id": 5, "birth": 58, "last": 60, "dead": False, "live_birth": True},
            {"id": 6, "birth": 1, "last": 1, "dead": True, "live_birth": False, "cause": "4"},
            {"id": 7, "birth": 0, "last": 10, "dead": True, "live_birth": True, "cause": "5"},
        ]
        result = summarize_age_exposure(people, 60, 10)
        self.assertEqual(result["total_person_ticks"], 77)
        self.assertEqual(result["total_deaths"], 2)
        bands = result["age_bands"]
        self.assertEqual(bands["under1"]["person_ticks"], 27)
        self.assertEqual(bands["under1"]["deaths_by_cause"], {"2": 1})
        self.assertAlmostEqual(bands["under1"]["deaths_per_1000_pixel_years"], 10000 / 27, places=5)
        self.assertEqual(bands["1_to_4"]["person_ticks"], 40)
        self.assertEqual(bands["1_to_4"]["deaths_by_cause"], {"5": 1})
        self.assertEqual(bands["5_to_14"]["person_ticks"], 10)
        self.assertIsNone(bands["100_plus"]["deaths_per_1000_pixel_years"])
        late = summarize_age_exposure(people, 60, 10, start=10)
        self.assertEqual(late["total_person_ticks"], 52)
        self.assertEqual(late["total_deaths"], 0)
        with self.assertRaises(ValueError):
            summarize_age_exposure(people + [people[1]], 60, 10)
        with self.assertRaises(ValueError):
            summarize_age_exposure([dict(people[1], live_birth=False)], 60, 10)

    def test_report_survival_denominator_excludes_ambiguous_fatal_delivery(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "seed-43-natural.csv"
            path.write_text("requested_seed,tick,births,deaths,living,status,food,water\n"
                            "43,20,2,1,3,running,100,200\n")
            ledger = path.with_suffix(".pixels.csv")
            ledger.write_text("pixel_id,tick,birth_tick,event,death_cause,parent1,parent2\n"
                              "3,0,0,death,4,1,2\n"
                              "4,0,0,birth,0,1,2\n"
                              "4,20,0,sample,0,1,2\n")
            result = report(path, {"ticks_per_year": 10, "source_revision": "test",
                                   "profile": "fixture"})
            self.assertEqual(result["births"], 2)
            self.assertEqual(result["deaths"], 1)
            self.assertEqual(result["cohort_survival"]["1"]["eligible_births"], 1)
            self.assertEqual(result["cohort_survival"]["1"]["survival_percent"], 100)
            self.assertIsNone(result["mean_observed_death_age"])
            self.assertEqual(result["age_mortality_exposure"]["total_deaths"], 0)
            self.assertEqual(result["live_birth_evidence"]["ambiguous_fatal_deliveries"], 1)

if __name__ == "__main__":
    unittest.main()
