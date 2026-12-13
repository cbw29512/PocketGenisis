"""Exercise current compiled unified writer against its real release-audit profile."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from audit_economic_work import audit
from audit_personality_prefix import meta
from audit_unified_qualification import require_profile
from audit_prospecting import audit as audit_prospecting
from audit_recovery import audit as audit_recovery
from observatory_segment_prefix import committed_prefix
from check_regional_statistics import verify as verify_regions


class UnifiedProfileTest(unittest.TestCase):
    def test_real_resumed_writer_is_admitted_by_economic_auditor(self):
        repo = Path(__file__).resolve().parent.parent
        revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            binary = root / "runner"
            subprocess.run(["g++", "-std=c++17", "-O0", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-fwrapv", "-ffp-contract=off",
                            "-DPG_LAB_MVP_WIRING_EXPERIMENT", "-DPG_CONFLICT_GATE_FACES=500",
                            "-DPG_CONFLICT_ESCALATION_FACES=500", "-DPG_CONFLICT_MAX_DAMAGE=100",
                            f'-DPG_SOURCE_REV="{revision}"', "-Icore",
                            "tools/lab_full_engine.cpp", "-o", str(binary)], cwd=repo, check=True)
            cmd = [str(binary), "--seed", "1", "--cadence", "43200", "--output", str(root / "run")]
            subprocess.run(cmd + ["--target-tick", "3"], capture_output=True, check=True)
            subprocess.run(cmd + ["--target-tick", "6", "--resume"], capture_output=True, check=True)
            world = root / "run/seed-1"
            info = meta(world / "run.meta")
            require_profile(info, revision)
            result = audit(world, 6)
            self.assertEqual(result["checkpoint_tick"], 6)
            self.assertEqual(result["residence_history"]["occupied"], 0)
            # New latent natural minerals are included in the same real
            # regional accounting, not shifted into population columns.
            self.assertEqual(info["planet_endowment_version"], "1")
            _, spans = committed_prefix(world, 6)
            self.assertEqual(audit_prospecting(spans, info)["paid_surveys"], 0)
            self.assertEqual(audit_recovery(spans, info, "seed-1")["active_episodes"], 0)
            for segment in (world / "segments").glob("*.segment"):
                self.assertGreater(verify_regions(segment / "seed-1.years.csv", segment / "seed-1.regions.csv"), 0)
            self.assertEqual(info["work_accident_version"], "4")
            self.assertEqual(info["unified_preservation_version"], "3")
            with self.assertRaisesRegex(ValueError, "exact source identity mismatch"):
                require_profile(dict(info, unified_preservation_version="1"), revision)
            # Unsupported work policy still fails closed, before any history is read.
            path = world / "run.meta"
            raw = path.read_text()
            path.write_text(raw.replace("work_accident_version=4", "work_accident_version=99"))
            with self.assertRaisesRegex(ValueError, "material batch policy"):
                audit(world, 6)
