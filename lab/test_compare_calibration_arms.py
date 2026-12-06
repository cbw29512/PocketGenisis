"""Synthetic provenance and denominator checks; not a simulation result."""
import json
import tempfile
import unittest
from pathlib import Path

from compare_calibration_arms import compare, FLAGS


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
                    starvation=0, dehydration=0, old_age=0, disease=0, parental_childbirth=0)
        data["demographic_audit"] = dict(audit, mortal_person_years=500, fatal_deliveries=0,
            birth_cohort_survival={a:dict(eligible_births=0,reached_age=0) for a in ("1","5","15")},
            disease_evidence=dict(raw_dice_faces_recorded=True, events={"introduction":0},
                opportunities={"introduction_gate":dict(attempts=600,successes=0,
                    expected_successes=0.3 if arm=="E" else 30,skipped=0)}))
        data["economic_work_audit"] = dict(audit, reconciled_engine_totals={"meals":0})
        data["career_time_audit"] = dict(audit, paid_ticks={"4":0})
        (folder/"summary.json").write_text(json.dumps(data))
        (folder/"source-revision.txt").write_text(revision+"\n")
        (folder/"compiler.txt").write_text("fixture compiler\n")
        (folder/"flags.txt").write_text("-DTEST\n"+(FLAGS[arm]+"\n" if arm!="E" else ""))

    def test_pairing_and_null_denominator(self):
        report = compare(self.root,"G",25)
        self.assertEqual(report["paired_deltas"]["introduction_gate_expected_successes"]["pairs"],3)
        self.assertAlmostEqual(report["paired_deltas"]["introduction_gate_expected_successes"]["mean"],29.7)
        self.assertIsNone(report["paired_deltas"]["age_1_mortality_percent"]["mean"])
        self.assertEqual(report["paired_deltas"]["age_1_mortality_percent"]["pairs"],0)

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
