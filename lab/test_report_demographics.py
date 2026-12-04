"""Synthetic cases for the live demographic reader; no simulation required."""
import tempfile
import unittest
from pathlib import Path

from lab.report_demographics import population_history, report, survival
from lab.demographic_cohorts import cohort_evidence
from lab.longevity_statistics import summarize as longevity_summary
from lab.instability_statistics import summarize as instability_summary


class DemographicTests(unittest.TestCase):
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
            self.assertIsNone(result["compiled_longevity_rules"])
            rules = path.with_suffix(".longevity-rules.json")
            rules.write_text('{"schema": 1, "scope": "compiled_lab_rules", '
                             '"ticks_per_year": 10, "biological_median_years": 45, '
                             '"fertility_end_age_years": 55}')
            result = report(path, config)
            self.assertEqual(result["compiled_longevity_rules"]["biological_median_years"], 45)
            self.assertEqual(result["compiled_longevity_rules"]["fertility_end_age_years"], 55)
            self.assertEqual(result["living"], 3)
            self.assertEqual(result["individual_status"], "aligned")
            self.assertEqual(result["cohort_survival"]["1"]["survival_percent"], 50)
            self.assertEqual(result["deaths_by_age"]["under1"], 1)
            self.assertEqual(result["mean_observed_death_age"], 0.5)
            self.assertEqual(result["oldest_living_mortal_age"], 2)
            self.assertEqual(result["longevity_statistics"]["right_censored_living_mortals"], 1)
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
            self.assertIsNone(pending["longevity_statistics"])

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
            {"id": 5, "birth": 199, "last": 205, "dead": True,
             "cause": "2", "live_birth": True, "parents": ("3", "4")},
            {"id": 6, "birth": 199, "last": 206, "dead": True,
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

    def test_longevity_and_parent_age_statistics(self):
        # Two founders, an old mortal, a living parent and a fatal delivery.
        people = [
            {"id": 1, "birth": 0, "last": 1600, "dead": False,
             "live_birth": False, "parents": (None, None)},
            {"id": 3, "birth": 10, "last": 1510, "dead": True,
             "live_birth": True, "parents": ("1", "2")},
            {"id": 4, "birth": 10, "last": 1600, "dead": False,
             "live_birth": True, "parents": ("1", "2")},
            {"id": 5, "birth": 510, "last": 1600, "dead": False,
             "live_birth": True, "parents": ("3", "4")},
            {"id": 6, "birth": 520, "last": 520, "dead": True,
             "live_birth": False, "parents": ("3", "4")},
        ]
        result = longevity_summary(people, 1600, 10)
        self.assertEqual(result["right_censored_living_mortals"], 2)
        self.assertIsNone(result["unrestricted_life_expectancy_years"])
        self.assertIsNone(result["closed_observed_cohort_mean_lifespan_years"])
        self.assertEqual(result["oldest_recorded_mortal"],
                         {"id": 4, "age_years": 159.0, "alive": True})
        cohort = result["restricted_cohort_survival"]["150"]
        self.assertEqual(cohort["eligible_live_births"], 2)
        self.assertEqual(cohort["survived_through_age"], 1)
        self.assertEqual(cohort["mean_years_lived_up_to_age"], 150)
        parents = result["parent_delivery_age"]
        self.assertEqual(parents["founder_parent_slots"], 4)
        self.assertEqual(parents["mortal_parent_slots"], 4)
        self.assertEqual(parents["mean_mortal_age_years"], 50.5)
        self.assertEqual(parents["mortal_slots_by_age"], {"50": 2, "51": 2})
        self.assertIsNone(result["conception_attempt_age_statistics"])
        self.assertIsNone(result["local_fertility_end_age_years"])

    def test_longevity_closed_cohort_and_missing_parent(self):
        person = {"id": 3, "birth": 10, "last": 60, "dead": True,
                  "live_birth": True, "parents": ("1", None)}
        result = longevity_summary([person], 100, 10)
        self.assertEqual(result["closed_observed_cohort_mean_lifespan_years"], 5)
        self.assertEqual(result["restricted_cohort_survival"]["5"]["survived_through_age"], 0)
        self.assertEqual(result["parent_delivery_age"]["unknown_parent_slots"], 1)
        self.assertIsNone(result["parent_delivery_age"]["mean_mortal_age_years"])
        self.assertIsNone(result["restricted_cohort_survival"]["18"]["mean_years_lived_up_to_age"])
        self.assertIsNone(longevity_summary([], 0, 10)["oldest_recorded_mortal"])
        with self.assertRaises(ValueError):
            longevity_summary([dict(person, last=101)], 100, 10)
        with self.assertRaises(ValueError):
            longevity_summary([person, person], 100, 10)

    def test_sampled_instability_and_mortal_recovery(self):
        rows = [
            {"tick": 0, "living": 2, "food": 100, "water": 50},
            {"tick": 10, "living": 12, "food": 120, "water": 40},
            {"tick": 20, "living": 2, "food": 60, "water": 30},
            {"tick": 30, "living": 4, "food": 90, "water": 60},
            {"tick": 40, "living": 2, "food": 80, "water": 55},
        ]
        result = instability_summary(rows, 40, 10)
        self.assertEqual(result["mortal_extinction_transitions"], 2)
        self.assertEqual(result["mortal_recovery_transitions"], 1)
        self.assertEqual(result["largest_sample_gap_years"], 1)
        food = result["metrics"]["food"]
        self.assertEqual(food["max_drawdown_units"], 60)
        self.assertEqual(food["max_drawdown_fraction"], 0.5)
        self.assertEqual(food["sampled_net_decreases"], 70)
        self.assertEqual(food["sampled_net_increases"], 50)
        self.assertEqual(result["metrics"]["mortal_population"]["max_drawdown_fraction"], 1)
        self.assertIsNone(result["metrics"]["wildlife"])
        self.assertIsNone(instability_summary(rows[:1], 0, 10)
                          ["metrics"]["mortal_population"]["max_drawdown_fraction"])
        with self.assertRaises(ValueError):
            instability_summary(rows, 45, 10)
        with self.assertRaises(ValueError):
            instability_summary([rows[0], rows[0]], 0, 10)

    def test_bad_population_ledger_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.csv"
            path.write_text("tick,births,deaths,living\n10,2,0,999\n")
            with self.assertRaises(ValueError):
                population_history(path, 10)


if __name__ == "__main__":
    unittest.main()
