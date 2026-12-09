"""Verify local publication using the already tested live reader boundary."""
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from observatory_live_publication import publish_live

WORLD = "11111111-1111-4111-8111-111111111111"


class LivePublicationTest(unittest.TestCase):
    def test_identity_conflict_rollback_and_separate_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "run"
            root.mkdir()
            output = Path(tmp) / "observer" / "world.json"
            info = dict(source_revision="a"*40, accepted_seed="42",
                        requested_seed="1", profile_identity="123",
                        ticks_per_year="43200")
            (root / "run.meta").write_text(
                "".join(f"{k}={v}\n" for k, v in info.items()))
            checkpoint = {**info, "tick": 100, "map_width": 100, "map_height": 60}
            result = dict(checkpoint=checkpoint, metrics={"living": "2", "food": "9007199254740993"},
                          unsupported_death_causes=["warfare_deaths"])
            current = dict(checkpoint=checkpoint, pixels=[{"pixel_id": "1"}, {"pixel_id": "2"}],
                           buildings=[], terrain=None, terrain_scope=None, status_colors=None)
            with (patch("observatory_live_publication.committed_checkpoint", return_value=checkpoint),
                  patch("observatory_live_publication.live_world", return_value=result),
                  patch("observatory_live_publication.live_map", return_value=current)):
                self.assertEqual(publish_live(root, WORLD, output), 100)
                first = output.read_bytes()
                self.assertEqual(json.loads(first)["summary"]["food"], "9007199254740993")
                self.assertNotIn(str(root), first.decode())
                publish_live(root, WORLD, output)
                self.assertEqual(first, output.read_bytes())
                with self.assertRaises(ValueError):
                    publish_live(root, WORLD, root / "world.json")
                self.assertEqual(len(json.loads(first)["map"]["pixels"]), 2)
                result["metrics"]["food"] = "9007199254740994"
                with self.assertRaisesRegex(ValueError, "Conflicting publication"):
                    publish_live(root, WORLD, output)
                checkpoint["tick"] = 99
                with self.assertRaisesRegex(ValueError, "older tick"):
                    publish_live(root, WORLD, output)
                self.assertEqual(first, output.read_bytes())
                checkpoint["tick"] = 101
                current["checkpoint"] = {**checkpoint, "tick": 102}
                with self.assertRaisesRegex(ValueError, "Mixed checkpoint"):
                    publish_live(root, WORLD, output)
                current["checkpoint"] = checkpoint
                self.assertEqual(publish_live(root, WORLD, output), 101)
                self.assertEqual(json.loads(output.read_bytes())["manifest"]["tick"], 101)


if __name__ == "__main__":
    unittest.main()
