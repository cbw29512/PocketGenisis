"""Genesis origins, fatal deliveries, censored cohorts and disease draws."""
import csv
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from audit_demographic_prefix import run
from disease_segment_statistics import summarize
from observatory_evidence import DEATH_CAUSES


class DemographicPrefixTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.info = dict(requested_seed=1, accepted_seed=42, cadence=100,
                         source_revision="a"*40, profile_identity=1, rules_id=2,
                         mechanic_bits=0, ticks_per_year=100, genesis_policy_version=8)
        self.meta(self.root / "run.meta", self.info)
        self.folder = self.root / "segments" / "0-2000.segment"
        self.folder.mkdir(parents=True)
        self.meta(self.folder / "segment.meta", dict(self.info, schema=2, metrics_scope="segment",
                  status="year", start_tick=0, end_tick=2000))
        self.people = [(0, "creation", 3, 0, 0, 18, 3),
                       (10, "birth", 4, 10, 0, 0, 0),
                       (15, "death", 5, 15, 4, 0, 0),
                       (60, "death", 4, 10, 2, 0, 0),
                       (900, "death", 3, 0, 3, 18, 3),
                       (1999, "birth", 6, 1999, 0, 0, 0),
                       (2000, "sample", 6, 1999, 0, 0, 0)]
        self.write_people()
        self.write("years", ("tick", "living", "births", "created", "deaths", *DEATH_CAUSES.values()),
                   [(2000, 3, 3, 1, 3, 0, 1, 1, 1, 0, 0)])
        self.write("disease", ("tick", "event", "strain", "pixel_id"), [])
        self.write("disease-rolls", ("tick", "roll_kind", "drawn", "success", "winning_faces",
                                    "total_faces", "skip_reason", "strain", "pixel_id"),
                   [(100, "introduction_gate", 1, 1, 5, 10000, "", 0, 0),
                    (100, "introduction_exposure", 0, "", "", "", "immune", 0, 3)])

    def meta(self, path, values):
        path.write_text("".join(f"{k}={v}\n" for k, v in values.items()))

    def write(self, name, header, records):
        with (self.folder / f"seed-1.{name}.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(header)
            writer.writerows(records)

    def write_people(self):
        self.write("pixels", ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                              "initial_age_years", "genesis_generation_id"), self.people)

    def test_censoring_and_origin(self):
        result = run(self.root, 2000)
        self.assertEqual(result["fatal_deliveries"], 1)
        self.assertEqual(result["live_births"], 2)
        self.assertEqual(result["birth_cohort_survival"]["1"]["eligible_births"], 1)
        self.assertEqual(result["birth_cohort_survival"]["1"]["reached_age"], 0)
        self.assertEqual(result["deaths_by_biological_age"]["15_to_64"], 1)
        exposure = result["age_mortality_exposure"]
        self.assertEqual(exposure["total_person_ticks"], 951)
        self.assertEqual(exposure["total_deaths"], 2)
        self.assertEqual(exposure["age_bands"]["under1"]["person_ticks"], 51)
        self.assertEqual(exposure["age_bands"]["15_to_24"]["person_ticks"], 700)
        self.assertEqual(exposure["age_bands"]["25_to_44"]["person_ticks"], 200)
        self.assertEqual(exposure["age_bands"]["25_to_44"]["deaths_by_cause"], {"3": 1})
        self.assertEqual(result["postnatal_death_shares_percent"]["old_age"], 50)
        self.assertEqual(result["postnatal_death_shares_percent"]["dehydration"], 50)
        self.assertEqual(result["postnatal_death_shares_percent"]["childbirth"], 0)
        self.assertNotIn("wildlife_deaths", result["postnatal_death_shares_percent"])
        self.assertEqual(set(result["fixed_birth_cohort_to_15"]), {"1", "2", "5", "15"})
        self.assertTrue(all(row["eligible_births"] == 1 for row in
                            result["fixed_birth_cohort_to_15"].values()))
        self.assertEqual(result["disease_evidence"]["opportunities"]["introduction_gate"]["attempts"], 1)
        self.assertEqual(result["disease_evidence"]["opportunities"]["introduction_exposure"]["skipped"], 1)

    def test_unknown_hazard_policy_is_not_an_inactive_control(self):
        for key in ('predator_runtime_version', 'work_accident_version', 'conflict_runtime_version'):
            with self.subTest(key=key):
                self.meta(self.root / 'run.meta', dict(self.info, **{key: 999}))
                with self.assertRaisesRegex(ValueError, 'Unsupported hazard policy version'):
                    run(self.root, 2000)

    def test_current_combined_hazard_metadata_routes_to_independent_audits(self):
        self.meta(self.root / "run.meta", dict(
            self.info, predator_runtime_version=1, work_accident_version=3,
            conflict_runtime_version=3, conflict_observation_version=2,
            combined_hazard_version=1, combined_conflict_version=1))
        for i, cause in ((3, 9), (4, 8)):
            row = self.people[i]
            self.people[i] = (*row[:4], cause, *row[5:])
        self.write_people()
        self.write("years", ("tick", "living", "births", "created", "deaths",
                             *DEATH_CAUSES.values(), "wildlife_deaths", "accident_deaths",
                             "violence_deaths", "warfare_deaths", "disaster_deaths"),
                   [(2000, 3, 3, 1, 3, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0)])
        # This fixture exercises reader routing; dedicated audits validate the raw receipts.
        with (patch("audit_predator_prefix.audit", return_value={}) as wildlife,
              patch("audit_work_accidents.audit", return_value={}) as accident,
              patch("audit_conflict_prefix.audit", return_value={}) as conflict):
            out = run(self.root, 2000)
            for delegate in (wildlife, accident, conflict):
                delegate.assert_called_once()
        self.assertEqual((out["accident_deaths"], out["violence_deaths"]), (1, 1))
        self.assertNotIn("disaster_deaths", out["postnatal_death_shares_percent"])

    def test_missing_and_duplicate(self):
        self.people.append((2000, "death", 4, 10, 2, 0, 0))
        self.write_people()
        with self.assertRaises(ValueError):
            run(self.root, 2000)
        self.people.pop()
        self.write_people()
        (self.folder / "seed-1.disease.csv").unlink()
        with self.assertRaises(OSError):
            run(self.root, 2000)

    def test_missing_disease_receipt(self):
        self.write("disease", ("tick", "event", "strain", "pixel_id"),
                   [(100, "transmission", 0, 3)])
        with self.assertRaisesRegex(ValueError, "receipts do not reconcile"):
            run(self.root, 2000)

    def test_actual_disease_draws(self):
        # Use a separate synthetic committed segment with native gate cadence.
        fields = ("tick", "roll_kind", "drawn", "success", "winning_faces",
                  "total_faces", "skip_reason", "strain", "pixel_id",
                  "base_winning_faces", "exposure_modifier_percent", "roll")
        rows = [(3600, "introduction_gate", 1, 1, 500, 10000, "", 0, 0, 500, 100, 499),
                (3600, "introduction_exposure", 1, 0, 1000, 10000, "", 0, 3, 2000, 50, 1000)]
        info = dict(disease_roll_evidence_version="2", disease_introduction_winning_faces="500")
        self.write("disease-rolls", fields, rows)
        segments = [(0, 3600, self.folder)]
        report = summarize(segments, "seed-1", 0, info, [])
        self.assertEqual(report["verified_draws"], 2)
        self.assertTrue(report["raw_dice_faces_recorded"])
        # A forged successful outcome and a wrong configured gate both fail.
        for bad in (rows[0][:-1] + (500,), rows[0][:4] + (499,) + rows[0][5:]):
            self.write("disease-rolls", fields, [bad, rows[1]])
            with self.assertRaisesRegex(ValueError, "disagrees"):
                summarize(segments, "seed-1", 0, info, [])
        self.write("disease-rolls", fields, rows)
        with self.assertRaisesRegex(ValueError, "compiled policy"):
            summarize(segments, "seed-1", 0, dict(info, disease_introduction_winning_faces="5"), [])

    def test_missing_prefix(self):
        with self.assertRaises(ValueError):
            run(self.root, 2001)
