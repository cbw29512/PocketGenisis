"""Synthetic cases for the live demographic reader; no simulation required."""
import tempfile
import unittest
from pathlib import Path

from lab.report_demographics import population_history, report, survival
from lab.demographic_cohorts import cohort_evidence


class DemographicTests(unittest.TestCase):
    def test_mature_cohorts_exclude_recent_births_and_do_not_count_live_as_dead(self):
        people = [{"birth": 0, "last": 5, "dead": True},
                  {"birth": 0, "last": 20, "dead": False},
                  {"birth": 19, "last": 19, "dead": True}]
        ages = survival(people, 20, 10)
        self.assertEqual(ages["1"], {"eligible_births": 2, "reached_age": 1,
                                    "survival_percent": 50.0})
        self.assertEqual(ages["2"]["reached_age"], 1)
        self.assertIsNone(ages["5"]["survival_percent"])

    def test_live_csv_partial_tail_and_snapshot_alignment(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "seed-43-natural.csv"
            path.write_text("requested_seed,tick,births,deaths,living,status,food,water,under2_deaths\n"
                            "43,0,0,0,2,running,100,200,0\n"
                            "43,20,2,1,3,running,90,180,1\n"
                            "43,21,2")
            ledger = path.with_suffix(".pixels.csv")
            ledger.write_text("pixel_id,tick,birth_tick,event\n"
                              "1,0,0,sample\n2,0,0,sample\n"
                              "3,0,0,birth\n4,0,0,birth\n3,5,0,death\n"
                              "4,20,0,sample\n4,21,0,sample\n")
            config = {"ticks_per_year": 10, "source_revision": "fixture",
                      "profile": "fixture"}
            result = report(path, config)
            self.assertEqual(result["living"], 3)
            self.assertEqual(result["individual_status"], "aligned")
            self.assertEqual(result["cohort_survival"]["1"]["survival_percent"], 50)
            self.assertEqual(result["deaths_by_age"]["under1"], 1)
            self.assertEqual(result["mean_observed_death_age"], 0.5)
            self.assertEqual(result["oldest_living_mortal_age"], 2)
            self.assertEqual(result["last_interval"]["births"], 2)
            self.assertEqual(result["live_birth_evidence"]["recorded_live_births"], 2)
            self.assertEqual(result["live_birth_evidence"]["fixed_cohort_max_age"], 2)
            # A concurrent reader may see aggregate evidence before individual
            # samples have been flushed. No inferred mortality statistics.
            ledger.write_text("pixel_id,tick,birth_tick,event\n"
                              "3,0,0,birth\n4,0,0,birth\n3,5,0,death\n")
            pending = report(path, config)
            self.assertEqual(pending["individual_status"], "not_aligned_at_snapshot")
            self.assertIsNone(pending["cohort_survival"])

    def test_fixed_cohort_excludes_fatal_deliveries_and_recent_births(self):
        people = [
            {"id": 3, "birth": 0, "last": 5, "dead": True,
             "cause": "2", "live_birth": True, "parents": ("1", "2")},
            {"id": 4, "birth": 0, "last": 100, "dead": False,
             "cause": "0", "live_birth": True, "parents": ("1", "2")},
            {"id": 5, "birth": 1, "last": 1, "dead": True,
             "cause": "4", "live_birth": False, "parents": ("1", "2")},
            {"id": 6, "birth": 95, "last": 100, "dead": False,
             "cause": "0", "live_birth": True, "parents": ("1", "2")},
        ]
        result = cohort_evidence(people, 100, 10)
        self.assertEqual(result["recorded_live_births"], 3)
        self.assertEqual(result["ambiguous_fatal_deliveries"], 1)
        self.assertEqual(result["fixed_cohort_max_age"], 5)
        self.assertEqual(result["fixed_cohort_survival"]["1"]["eligible_births"], 2)
        self.assertEqual(result["fixed_cohort_survival"]["5"]["eligible_births"], 2)
        self.assertEqual(result["fixed_cohort_survival"]["1"]["survival_percent"], 50)
        self.assertEqual(result["fixed_cohort_survival"]["5"]["survival_percent"], 50)
        self.assertEqual(result["infant_deaths_by_cause"], {"dehydration": 1})
        self.assertEqual(result["infant_deaths_by_parent_status"], {"both_alive": 1})
        self.assertEqual(result["person_years"], 11.0)

    def test_parent_death_same_tick_is_not_confirmed_orphaning(self):
        people = [
            {"id": 3, "birth": 0, "last": 200, "dead": True,
             "cause": "3", "live_birth": True, "parents": ("1", "2")},
            {"id": 4, "birth": 0, "last": 205, "dead": True,
             "cause": "3", "live_birth": True, "parents": ("1", "2")},
            {"id": 5, "birth": 201, "last": 205, "dead": True,
             "cause": "2", "live_birth": True, "parents": ("3", "4")},
            {"id": 6, "birth": 201, "last": 206, "dead": True,
             "cause": "2", "live_birth": True, "parents": ("3", "4")},
        ]
        result = cohort_evidence(people, 210, 10)
        self.assertEqual(result["infant_deaths_by_parent_status"],
                         {"both_previously_dead": 1, "uncertain": 1})

    def test_missing_birth_is_not_silently_counted_as_fatal_delivery(self):
        people = [{"id": 3, "birth": 1, "last": 5, "dead": True,
                   "cause": "2", "live_birth": False, "parents": ("1", "2")}]
        with self.assertRaises(ValueError):
            cohort_evidence(people, 10, 10)

    def test_bad_population_ledger_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.csv"
            path.write_text("tick,births,deaths,living\n10,2,0,999\n")
            with self.assertRaises(ValueError):
                population_history(path, 10)


if __name__ == "__main__":
    unittest.main()
