"""Validate evidence references and the candidate demographic calibration."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = json.loads((ROOT / "lab/demographic_reference.json").read_text())
EFFECTS = json.loads((ROOT / "lab/demographic_technology_effects.json").read_text())
CATALOG = json.loads((ROOT / "lab/technology_catalog.json").read_text())


def candidate_probability(age_bps, health, nutrition, motivation):
    base = 500
    health_bps = min(health, 100) * 100
    nutrition_odds_bps = 9100 + 9 * min(nutrition, 100)
    motivation_bps = 1000 + 90 * min(motivation, 100)
    pre_nutrition = base * age_bps * health_bps * motivation_bps / 10000**3
    odds = pre_nutrition / (1000 - pre_nutrition) * nutrition_odds_bps / 10000
    return round(1000 * odds / (1 + odds))


class DemographicCalibrationTests(unittest.TestCase):
    def test_agta_age_band_deaths_reconcile_to_survival(self):
        cohort = REFERENCE["benchmarks"]["agta_child_survival"]
        deaths = sum(cohort[key] for key in (
            "deaths_before_age_1_fraction_of_live_births",
            "deaths_age_1_to_5_fraction_of_live_births",
            "deaths_age_5_to_15_fraction_of_live_births",
        ))
        self.assertAlmostEqual(1 - deaths, cohort["survival_to_age_16"], places=9)
        self.assertAlmostEqual(cohort["survival_to_age_16"], 0.611, places=3)
        self.assertEqual(cohort["period_total_fertility_rate"], 7.7)
        self.assertEqual(cohort["mobile_mothers_period_total_fertility_rate"], 6.6)

    def test_forager_reference_values(self):
        forager = REFERENCE["benchmarks"]["forager_reference"]
        self.assertEqual(forager["survival_to_age_15"], 0.60)
        self.assertEqual(forager["mean_interbirth_interval_months"], 41.3)
        self.assertEqual(forager["mean_age_first_reproduction_years"], 19.7)
        self.assertEqual(forager["mean_age_last_reproduction_years"], 39.0)

    def test_agriculture_is_context_dependent_not_one_global_bonus(self):
        effects = REFERENCE["benchmarks"]["agta_child_survival"]
        finland = REFERENCE["benchmarks"]["preindustrial_northern_finland"]
        self.assertGreater(effects["permanent_settlement_child_mortality_rate_increase"], 0)
        self.assertGreater(finland["agricultural_finns"]["mean_births"],
                           finland["traditional_finns"]["mean_births"])
        self.assertIn("No universal", REFERENCE["unresolved_calibration"]["agriculture"])

    def test_under_nutrition_hazard_ratios_are_not_probabilities(self):
        nutrition = REFERENCE["benchmarks"]["undernutrition"]
        self.assertGreater(nutrition["under_five_mortality_hazard_ratio_severe_wasting"], 10)
        self.assertEqual(nutrition["preconception_evidence_certainty"], "very_low")
        self.assertEqual(nutrition["preconception_underweight_live_birth_effect"], "uncertain")

    def test_candidate_probability_factors(self):
        self.assertAlmostEqual(candidate_probability(10000, 100, 100, 100), 500)
        self.assertAlmostEqual(candidate_probability(10000, 50, 100, 100), 250)
        self.assertAlmostEqual(candidate_probability(10000, 100, 0, 100), 476)
        self.assertAlmostEqual(candidate_probability(10000, 100, 100, 0), 50)
        self.assertAlmostEqual(candidate_probability(3500, 100, 100, 100), 175)
        self.assertAlmostEqual(candidate_probability(1000, 100, 100, 100), 50)

    def test_age_curve_matches_code(self):
        expected = [tuple(item) for item in REFERENCE["candidate_model"]["pair_age_factor_bps"]]
        source = (ROOT / "core/age_fertility.hpp").read_text()
        block = source.split("curve{{", 1)[1].split("}}", 1)[0]
        actual = [tuple(map(int, pair)) for pair in re.findall(r"\{(\d+),(\d+)\}", block)]
        self.assertEqual(actual, expected)

    def test_technology_effects_are_catalogued_but_not_live(self):
        catalog_ids = {node["id"] for node in CATALOG["nodes"]}
        self.assertEqual(EFFECTS["status"], "design_only")
        for effect in EFFECTS["effects"]:
            self.assertIn(effect["technology_id"], catalog_ids)
            self.assertIsNone(effect["runtime_coefficients"])


if __name__ == "__main__":
    unittest.main()
