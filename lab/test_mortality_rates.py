"""Regression tests for exposure denominators and censoring."""
import unittest

from lab.mortality_rates import estimate


def person(ident, age, dead=False, cause="0", live=True):
    return {"id": ident, "birth": 0, "last": age, "dead": dead,
            "cause": cause, "live_birth": live}


class MortalityTests(unittest.TestCase):
    def test_exposure_and_censoring(self):
        result = estimate([person(1, 10000), person(2, 10000),
                           person(3, 50, True, "5"), person(4, 100),
                           person(5, 200, True, "1"),
                           person(6, 0, True, "4", False)], 100)
        self.assertEqual(result["recorded_live_births"], 3)
        self.assertEqual(result["excluded_ambiguous_deliveries"], 1)
        infant = result["age_bands"]["0-0"]
        self.assertEqual(infant["exposure_ticks"], 250)
        self.assertEqual(infant["causes"], {"disease": 1})
        self.assertEqual(infant["deaths_per_1000_person_years"], 400)
        self.assertEqual(result["age_bands"]["1-4"]["exposure_ticks"], 100)
        self.assertEqual(result["age_bands"]["1-4"]["causes"], {"starvation": 1})
        self.assertAlmostEqual(result["survival_curve"][0]["survival"], 2/3)
        self.assertEqual(result["median_survival_years"], 2)
        self.assertAlmostEqual(result["restricted_mean_years"], 1.5)

    def test_ties_and_no_deaths(self):
        result = estimate([person(3, 100, True, "3"), person(4, 100)], 100)
        self.assertEqual(result["median_survival_years"], 1)
        self.assertEqual(result["survival_curve"][0]["at_risk"], 2)
        result = estimate([person(3, 1000)], 100)
        self.assertIsNone(result["median_survival_years"])
        self.assertEqual(result["restricted_mean_years"], 10)
        self.assertIsNone(result["age_bands"]["80+"]["deaths_per_1000_person_years"])

    def test_invalid_and_empty(self):
        self.assertIsNone(estimate([], 100)["restricted_mean_years"])
        with self.assertRaises(ValueError):
            estimate([person(3, -1)], 100)
        with self.assertRaises(ValueError):
            estimate([person(3, 10, live=False)], 100)
        with self.assertRaises(ValueError):
            estimate([], 0)


if __name__ == "__main__":
    unittest.main()
