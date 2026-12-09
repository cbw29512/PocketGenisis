"""Device-wire fixture and durable collector admission regression."""
import json
import sqlite3
import tempfile
import unittest
from pathlib import Path
from uuid import UUID

from observatory_device_relay import decode, ingest, latest, PREFIX

WORLD = UUID("01000000-0000-4000-8000-000000000000")


class RelayTest(unittest.TestCase):
    def test_replay_conflict_and_rollback(self):
        # Values match tests/observer_telemetry_test.cpp's producer fixture.
        data = dict(schema_version=1, rules_version=1, world_id=WORLD.hex,
                    official=False, tick="9007199254740993", checkpoint_generation="9",
                    history_scope="resident", founder_count=2, living_descendants=1,
                    recorded_deaths=2, recorded_live_births=2, fatal_births=1,
                    active_pregnancies=0, lost_gestations="2", life_stages=[0,1,0,0,0],
                    death_causes=[0,0,0,1,1,0], unknown_deaths=0,
                    food="10", water="30", wood="20", stone="40")
        def frame():
            return PREFIX + json.dumps(data).encode() + b"\n"
        with tempfile.TemporaryDirectory() as tmp:
            db = Path(tmp) / "relay.sqlite"
            self.assertEqual(ingest(db, decode(frame(), WORLD, False)), "accepted")
            self.assertEqual(ingest(db, decode(frame(), WORLD, False)), "duplicate")
            before = latest(db)
            data["food"] = "11"
            with self.assertRaisesRegex(ValueError, "Conflicting"):
                ingest(db, decode(frame(), WORLD, False))
            data["checkpoint_generation"] = "10"
            data["tick"] = "9007199254740992"
            with self.assertRaisesRegex(ValueError, "Regressive"):
                ingest(db, decode(frame(), WORLD, False))
            self.assertEqual(latest(db), before)
            data["tick"] = "9007199254740994"
            self.assertEqual(ingest(db, decode(frame(), WORLD, False)), "accepted")
            with sqlite3.connect(db) as conn:
                self.assertEqual(conn.execute("SELECT count(*) FROM frames").fetchone()[0], 2)
            with self.assertRaisesRegex(ValueError, "Foreign"):
                decode(frame(), WORLD, True)
            data["life_stages"] = [0,2,0,0,0]
            with self.assertRaisesRegex(ValueError, "totals"):
                decode(frame(), WORLD, False)


if __name__ == "__main__":
    unittest.main()
