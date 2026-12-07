"""Synthetic provenance and denominator checks; not a simulation result."""
import json
import tempfile
import unittest
from pathlib import Path

from compare_calibration_arms import compare, FLAGS, HAZARD_SCHEMA, SHARED_SCHEMA, treatment_flags


class ComparisonTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for seed in (1,2,3):
            for arm in ("E","G"):
                self.write(seed, arm)

    def write(self, seed, arm, land=None, revision="a"*40):
        folder = self.root / f"seed-{seed}" / arm
        folder.mkdir(parents=True, exist_ok=True)
        audit = dict(source_revision=revision, checkpoint_tick=1080000)
        data = dict(arm=arm, requested_seed=seed, accepted_seed=str(seed), years=25,
                    tick=1080000, revision=revision, profile=arm, land_sha256=land or str(seed),
                    living=22, peak=22, births=0, deaths=0, discoveries=1,
                    starvation=0, dehydration=0, old_age=0, disease=0, parental_childbirth=0,
                    annual_attempts=10, annual_advances=2, annual_failures=8,
                    configured_ppm=3000000, effective_ppm=2500000)
        data["demographic_audit"] = dict(audit, mortal_person_years=500, fatal_deliveries=0, live_births=0,
            birth_cohort_survival={a:dict(eligible_births=0,reached_age=0) for a in ("1","5","15")},
            disease_evidence=dict(raw_dice_faces_recorded=True, events={"introduction":0},
                opportunities={"introduction_gate":dict(attempts=600,successes=0,
                    expected_successes=30 if arm in ("G","J","K","L") else 0.3,skipped=0)}))
        data["economic_work_audit"] = dict(audit, reconciled_engine_totals={"meals":0})
        data["career_time_audit"] = dict(audit, paid_ticks=dict.fromkeys(map(str, range(4,9)), 0))
        if arm in ("H","J","L"):
            data["wildlife_deaths"] = 0
            data["demographic_audit"]["wildlife_deaths"] = 0
            data["demographic_audit"]["wildlife_evidence"] = dict(
                scope="recorded_wilderness_exposure_only", opportunities=10,
                gate_winning_faces=100, expected_encounters=0.1, encounters=1,
                predator_threats=1, attacks=1, escapes=1, injuries=0, fatalities=0, damage=0)
        if arm in ("I","K","L"):
            data.update(wildlife_deaths=0, accident_deaths=0,
                        violence_deaths=0, warfare_deaths=0, disaster_deaths=0)
            for cause in ("wildlife_deaths", "accident_deaths", "violence_deaths",
                          "warfare_deaths", "disaster_deaths"):
                data["demographic_audit"][cause] = data[cause]
            data["career_time_audit"]["paid_ticks"].update({"4":3,"5":2})
            data["demographic_audit"]["work_accident_evidence"] = dict(
                scope="actual_completed_paid_task_exposure", opportunities=5,
                expected_accidents=0.005, accidents=0, injuries=0, fatalities=0,
                damage=0, role_opportunities={"4":3,"5":2})
        (folder/"summary.json").write_text(json.dumps(data))
        (folder/"source-revision.txt").write_text(revision+"\n")
        (folder/"compiler.txt").write_text("fixture compiler\n")
        (folder/"flags.txt").write_text("-DTEST\n"+("".join(flag+"\n" for flag in sorted(treatment_flags(arm))) if arm!="E" else ""))

    def test_pairing_and_null_denominator(self):
        report = compare(self.root,"G",25)
        self.assertEqual(report["paired_deltas"]["introduction_gate_expected_successes"]["pairs"],3)
        self.assertAlmostEqual(report["paired_deltas"]["introduction_gate_expected_successes"]["mean"],29.7)
        self.assertIsNone(report["paired_deltas"]["age_1_mortality_percent"]["mean"])
        self.assertEqual(report["paired_deltas"]["age_1_mortality_percent"]["pairs"],0)
        self.assertEqual(report["pairs"][0]["control"]["annual_research_effective_expected_advances"],2.5)
        self.assertEqual(report["pairs"][0]["control"]["annual_research_effective_success_percent"],25)

    def test_different_map(self):
        self.write(1,"G",land="different")
        with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
            compare(self.root,"G",25)

    def test_wrong_revision(self):
        self.write(1,"G",revision="b"*40)
        with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
            compare(self.root,"G",25)

    def test_extra_treatment(self):
        with (self.root/"seed-1"/"G"/"flags.txt").open("a") as stream:
            stream.write(FLAGS["F"]+"\n")
        with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
            compare(self.root,"G",25)

    def test_mislabeled_gate(self):
        path = self.root/"seed-1"/"G"/"summary.json"
        data = json.loads(path.read_text())
        data["demographic_audit"]["disease_evidence"]["opportunities"]["introduction_gate"]["expected_successes"] = 0.3
        path.write_text(json.dumps(data))
        with self.assertRaisesRegex(ValueError,"gate exposure disagrees"):
            compare(self.root,"G",25)

    def test_invalid_research_exposure(self):
        path = self.root/"seed-1"/"G"/"summary.json"
        data = json.loads(path.read_text())
        data["effective_ppm"] = 10000000
        path.write_text(json.dumps(data))
        with self.assertRaisesRegex(ValueError,"Invalid annual research"):
            compare(self.root,"G",25)

    def test_hazard_treatment_only(self):
        for seed in (1,2,3):
            self.write(seed,"H")
        report = compare(self.root,"H",25)
        self.assertEqual(report["pairs"][0]["wildlife_treatment_only"]["opportunities"],10)
        self.assertNotIn("wildlife_deaths",report["pairs"][0]["control"])
        self.assertEqual(report["paired_deltas"]["deaths"]["pairs"],3)

    def test_hazard_missing_schema(self):
        for seed in (1,2,3):
            self.write(seed,"H")
        path = self.root/"seed-1"/"H"/"flags.txt"
        path.write_text(path.read_text().replace(HAZARD_SCHEMA+"\n",""))
        with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
            compare(self.root,"H",25)

    def test_accident_role_reconciliation(self):
        for seed in (1,2,3):
            self.write(seed,"I")
        report = compare(self.root,"I",25)
        self.assertEqual(report["pairs"][0]["accident_treatment_only"]["opportunities"],5)

    def test_accident_rejects_invalid_role_evidence(self):
        for seed in (1,2,3):
            self.write(seed,"I")
        path = self.root/"seed-1"/"I"/"summary.json"
        for roles in ({"4":2,"5":3}, {"4":3,"5":1,"6":1},
                      {"4":3,"5":2,"99":0}, {"4":3,"5":2,"6":False},
                      {"4":6,"5":-1}, {"4":3.0,"5":2}):
            with self.subTest(roles=roles):
                self.write(1,"I")
                data = json.loads(path.read_text())
                data["demographic_audit"]["work_accident_evidence"]["role_opportunities"] = roles
                path.write_text(json.dumps(data))
                with self.assertRaisesRegex(ValueError,"[Aa]ccident exposure role"):
                    compare(self.root,"I",25)

    def test_accident_rejects_impossible_outcomes(self):
        for seed in (1,2,3):
            self.write(seed,"I")
        path = self.root/"seed-1"/"I"/"summary.json"
        for changes in ({"damage":1}, {"accidents":1,"injuries":1,"damage":101},
                        {"accidents":-1,"injuries":-1}, {"expected_accidents":0.0}):
            with self.subTest(changes=changes):
                self.write(1,"I")
                data = json.loads(path.read_text())
                data["demographic_audit"]["work_accident_evidence"].update(changes)
                path.write_text(json.dumps(data))
                with self.assertRaisesRegex(ValueError,"Invalid accident outcome"):
                    compare(self.root,"I",25)
        self.write(1,"I")
        data = json.loads(path.read_text())
        data["demographic_audit"]["accident_deaths"] = 1
        path.write_text(json.dumps(data))
        with self.assertRaisesRegex(ValueError,"Accident cause evidence"):
            compare(self.root,"I",25)

    def test_combined_disease_and_hazard_treatments(self):
        for arm, evidence in (("J", "wildlife_treatment_only"),
                              ("K", "accident_treatment_only")):
            for seed in (1,2,3):
                self.write(seed,arm)
            report = compare(self.root,arm,25)
            self.assertIn(evidence,report["pairs"][0])
            self.assertAlmostEqual(report["paired_deltas"]
                                   ["introduction_gate_expected_successes"]["mean"],29.7)
            path = self.root/"seed-1"/arm/"flags.txt"
            path.write_text(path.read_text().replace(FLAGS["G"]+"\n",""))
            with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
                compare(self.root,arm,25)

    def test_combined_wildlife_and_work(self):
        for seed in (1,2,3):
            self.write(seed,"L")
        report = compare(self.root,"L",25)
        self.assertIn("wildlife_treatment_only",report["pairs"][0])
        self.assertIn("accident_treatment_only",report["pairs"][0])
        path = self.root/"seed-1"/"L"/"flags.txt"
        path.write_text(path.read_text().replace(FLAGS["L"]+"\n",""))
        with self.assertRaisesRegex(ValueError,"Unmatched treatment pair"):
            compare(self.root,"L",25)
