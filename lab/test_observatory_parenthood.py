"""Join lifecycle and parenthood evidence emitted by the actual engine writers."""
import csv
import subprocess
import tempfile
import unittest
from pathlib import Path

from observatory_parenthood import family_stream


class ParenthoodWriterTest(unittest.TestCase):
    def test_real_delivery_and_personality_writers(self):
        repo = Path(__file__).resolve().parent.parent
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            binary = folder / "delivery"
            subprocess.run(["g++", "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-fwrapv", "-ffp-contract=off", "-Icore",
                            "tests/fixtures/lifetime_delivery.cpp", "-o", str(binary)],
                           cwd=repo, check=True)
            subprocess.run([str(binary), str(folder / "seed-1")], check=True, capture_output=True)
            with (folder / "seed-1.personality-events.csv").open(newline="") as f:
                effects = list(csv.DictReader(f))
            self.assertEqual(len(effects), 2)
            tick = int(effects[0]["tick"])
            pages = [[item[3] for item in family_stream(folder, "seed-1", tick-1, tick, str(i),
                                                        tick-1, tick)] for i in (3, 4, 5)]
            self.assertEqual([len(page) for page in pages], [1, 1, 1])
            for page, role in zip(pages, ("parent1", "parent2", "pixel_id")):
                item = page[0]
                self.assertEqual(item["matched_as"], [role])
                self.assertEqual(item["event_ref"], "delivery:5")
                self.assertEqual(item["row"]["event"], "birth")
                self.assertEqual([e["row"] for e in item["personality_effects"]], effects)
                self.assertEqual(item["evidence_refs"], pages[0][0]["evidence_refs"])
