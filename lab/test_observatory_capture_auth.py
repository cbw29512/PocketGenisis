"""Controlled authenticated bridge and isolated projection regression."""
import json
import tempfile
import unittest
from pathlib import Path
from uuid import UUID

from observatory_capture_auth import sign, accept, key_from_file
from observatory_device_relay import PREFIX, decode, ingest, latest
from observatory_resident_export import stage

WORLD = UUID("01000000-0000-4000-8000-000000000000")
KEY = bytes(range(32))  # fixture only; never a deployment key.


class CaptureTest(unittest.TestCase):
    def test_authentication_and_detached_history(self):
        data = dict(schema_version=1, rules_version=1, world_id=WORLD.hex,
                    official=True, tick="9007199254740993", checkpoint_generation="9",
                    history_scope="resident", founder_count=2, living_descendants=1,
                    recorded_deaths=2, recorded_live_births=2, fatal_births=1,
                    active_pregnancies=0, lost_gestations="2", life_stages=[0,1,0,0,0],
                    death_causes=[0,0,0,1,1,0], unknown_deaths=0,
                    food="10", water="30", wood="20", stone="40")
        def wire():
            return PREFIX + json.dumps(data).encode() + b"\n"
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            collector = root / "collector"
            collector.mkdir()
            db = collector / "frames.sqlite"
            dest = root / "staged"
            key_file = collector / "key"
            key_file.write_bytes(KEY)
            key_file.chmod(0o600)
            self.assertEqual(key_from_file(key_file), KEY)
            key_file.chmod(0o644)
            with self.assertRaises(ValueError):
                key_from_file(key_file)
            with self.assertRaisesRegex(ValueError, "authenticated"):
                ingest(db, decode(wire(), WORLD, True))
            envelope = sign(wire(), KEY, WORLD, True)
            with self.assertRaisesRegex(ValueError, "authentication"):
                accept(db, envelope.replace(b'"food": "10"', b'"food": "11"'), KEY, WORLD, True)
            self.assertFalse(db.exists())
            self.assertEqual(accept(db, envelope, KEY, WORLD, True), "accepted")
            self.assertEqual(accept(db, envelope, KEY, WORLD, True), "duplicate")
            self.assertEqual(latest(db)["telemetry"]["tick"], data["tick"])
            with self.assertRaisesRegex(ValueError, "approval"):
                stage(db, dest, WORLD, True)
            with self.assertRaisesRegex(ValueError, "isolated"):
                stage(db, collector / "public", WORLD, True, approved=True)
            data.update(checkpoint_generation="11", tick="9007199254740994")
            self.assertEqual(accept(db, sign(wire(), KEY, WORLD, True), KEY, WORLD, True), "accepted")
            output = stage(db, dest, WORLD, True, approved=True)
            value = json.loads(output.read_bytes())
            self.assertEqual(value["manifest"]["tick"], data["tick"])
            self.assertEqual(value["missing_generation_intervals"][0]["missing_generations"], "1")
            self.assertIsNone(value["lifetime_history"])
            self.assertNotIn(str(root), output.read_text())
            self.assertEqual(len(value["history"]), 2)
            before = output.read_bytes()
            stage(db, dest, WORLD, True, approved=True)
            self.assertEqual(before, output.read_bytes())


if __name__ == "__main__":
    unittest.main()
