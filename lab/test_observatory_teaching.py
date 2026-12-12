"""Qualify the shared learner/teacher identity using actual engine output."""
import csv
import subprocess
import tempfile
import unittest
from pathlib import Path

from observatory_teaching import teaching_stream


class TeachingWriterTest(unittest.TestCase):
    def test_real_teaching_writer_and_shared_identity(self):
        repo = Path(__file__).resolve().parent.parent
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            binary = folder / "teaching"
            subprocess.run(["g++", "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-fwrapv", "-Icore", "tests/lab_teaching_writer_test.cpp",
                            "-o", str(binary)], cwd=repo, check=True)
            subprocess.run([str(binary), str(folder / "seed-1")], check=True)
            with (folder / "seed-1.events.csv").open(newline="") as f:
                tick = int(next(csv.DictReader(f))["tick"])

            def read(target, lower=0, upper=tick):
                return [entry[3] for entry in teaching_stream(folder, "seed-1", 0, tick,
                                                               target, lower, upper)]
            educator, learner = read("3"), read("4")
            self.assertEqual((len(educator), len(learner)), (1, 1))
            self.assertEqual(educator[0]["event_ref"], learner[0]["event_ref"])
            self.assertEqual(educator[0]["evidence_refs"], learner[0]["evidence_refs"])
            self.assertEqual(educator[0]["matched_as"], ["teacher_id"])
            self.assertEqual(learner[0]["matched_as"], ["pixel_id"])
            path = folder / "seed-1.events.csv"
            lines = path.read_text().splitlines()
            path.write_text("\n".join(lines + lines[1:]) + "\n")
            # Duplicate announcements are rejected even outside the selected window.
            with self.assertRaisesRegex(ValueError, "Missing teaching receipt or announcement"):
                read("3", upper=tick-1)
