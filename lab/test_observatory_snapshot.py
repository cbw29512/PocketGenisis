"""Regression fixtures for the public snapshot boundary; no network calls."""
import csv
import json
import tempfile
import unittest
from pathlib import Path
from observatory_snapshot import WORLD, ECONOMY, build_snapshot, publish
from observatory_evidence import SPECIES
WORLD_ID = "11111111-1111-4111-8111-111111111111"
REVISION = "a" * 40
def write(path, fields, records):
    with path.open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(fields)
        writer.writerows(records)
class SnapshotTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.run = self.root / "seed-43" / "lab-world-test-civilization"
        self.run.mkdir(parents=True)
        (self.root / "source-revision.txt").write_text(REVISION)
        (self.run / "exit-code.txt").write_text("0")
        self.out = self.root / "public.json"
        summary = dict.fromkeys(WORLD, 0)
        summary.update(living=3, peak=4, births=2, deaths=1, old_age=1,
                       adults=1, wildlife=10, fish=2, discoveries=1)
        write(self.run / "world.csv", ("tick", "status", "accepted_seed", *WORLD),
              [(1000, "complete", 2**64-1, *(summary[k] for k in WORLD))])
        write(self.run / "world.services.csv", ("tick", *ECONOMY),
              [(1000, *([0] * len(ECONOMY)))])
        write(self.run / "world.ecology.csv", ("tick", *SPECIES),
              [(1000, 10, 0, 0, 0, 0, 0, 0, 2)])
        self.pfields = ("tick", "event", "pixel_id", "name_v1", "namesake_parent_id",
                        "parent1", "parent2", "birth_tick", "x", "y", "death_cause")
        self.people = [(800, "death", 4, "Mira Jr. #4", 2, 1, 2, 100, 0, 0, 3),
                       (1000, "sample", 1, "Aven #1", 0, 0, 0, 0, 0, 0, 0),
                       (1000, "sample", 2, "Mira #2", 0, 0, 0, 0, 0, 0, 0),
                       (1000, "sample", 3, "Toren #3", 0, 1, 2, 200, 1, 1, 0)]
        write(self.run / "world.pixels.csv", self.pfields, self.people)
        self.hfields = ("snapshot_tick", "category", "pixel_id", "name_v1",
                        "event_tick", "age_ticks", "achievement")
        self.hall = [(1000, "first_discovery", 1, "Aven #1", 10, "", "Fire"),
                     (1000, "oldest_living_mortal", 3, "Toren #3", 1000, 800, "Oldest living mortal"),
                     (1000, "longest_completed_lifespan", 4, "Mira Jr. #4", 800, 700, "Longest completed mortal lifespan")]
        write(self.run / "world.hall.csv", self.hfields, self.hall)
        self.bfields = ("tick", "event_kind", "building_local_id", "building_kind",
                        "site_slot", "tile", "x", "y", "started_tick", "finished_tick",
                        "builder_id", "work", "required_work", "stage",
                        "condition_percent", "repairer_id")
        self.building_events = [
            (100, "started", 100, "Shelter", 1, 64, 64, 0, 100, 0, 1, 0, 40, "building", "", ""),
            (150, "abandoned", 100, "Shelter", 1, 64, 64, 0, 100, 150, 1, 10, 40, "abandoned", "", ""),
            (200, "resumed", 100, "Shelter", 1, 64, 64, 0, 100, 0, 3, 10, 40, "building", "", ""),
            (250, "completed", 100, "Shelter", 1, 64, 64, 0, 100, 250, 3, 40, 40, "complete", 100, ""),
            (700, "repaired", 100, "Shelter", 1, 64, 64, 0, 100, 250, "", 40, 40, "complete", 90, 3),
        ]
        write(self.run / "world.buildings.csv", self.bfields, self.building_events)
        self.sfields = ("tick", "building_local_id", "building_kind", "site_slot",
                        "tile", "x", "y", "started_tick", "finished_tick",
                        "last_work_tick", "builder_id", "stage", "work", "required_work",
                        "condition_percent", "last_repair_tick", "last_repairer_id",
                        "manager_id", "manager_since", "manager_last_near", "manager_assignments",
                        "manager_vacancies", "occupied_beds", "bed_capacity")
        self.building_samples = [
            (1000, 100, "Shelter", 1, 64, 64, 0, 100, 250, 250, "", "complete",
             40, 40, 90, 700, 3, 3, 700, 700, 1, 0, 1, 2)
        ]
        write(self.run / "world.building-samples.csv", self.sfields, self.building_samples)
        write(self.run / "world.building-counts.csv", ("tick", "site_count"), [(1000, 1)])
    def build(self):
        return build_snapshot(self.run, WORLD_ID)
    def test_public_schema_and_identity(self):
        snapshot = self.build()
        publish(snapshot, self.out)
        actual = json.loads(self.out.read_text())
        self.assertEqual(actual["manifest"]["accepted_seed"], str(2**64-1))
        self.assertEqual(actual["manifest"]["status"], "ended")
        self.assertEqual(actual["pixels"][3]["namesake_parent_id"], "2")
        self.assertEqual(actual["pixels"][3]["death_tick"], 800)
        self.assertIsNone(actual["economy"]["mortal_farm_tasks"])
        self.assertEqual(len(actual["hall_of_fame"]), 3)
        self.assertEqual(actual["buildings"][0]["building_id"], f"{WORLD_ID}:building:100")
        self.assertEqual(actual["summary"]["construction_sites"]["total"], 1)
        self.assertEqual(actual["summary"]["construction_sites"]["by_stage"]["complete"], 1)
        self.assertEqual(actual["summary"]["construction_sites"]["by_kind"]["Shelter"], 1)
        self.assertEqual(actual["buildings"][0]["condition_percent"], 90)
        self.assertEqual(actual["buildings"][0]["contributor_ids"], ["1", "3"])
        self.assertEqual(len(actual["building_events"]), 5)
        self.assertEqual(actual["building_events"][4]["event_id"],
                         f"{WORLD_ID}:building:100:700:repaired")
        self.assertNotIn(str(self.root), self.out.read_text())

    def test_reject_mixed_tick_and_preserve_publication(self):
        publish(self.build(), self.out)
        old = self.out.read_bytes()
        write(self.run / "world.services.csv", ("tick", *ECONOMY),
              [(999, *([0] * len(ECONOMY)))])
        with self.assertRaises(ValueError):
            self.build()
        self.assertEqual(self.out.read_bytes(), old)

    def test_reject_wrong_hall_actor(self):
        self.hall[0] = (1000, "first_discovery", 1, "Fake #1", 10, "", "Fire")
        write(self.run / "world.hall.csv", self.hfields, self.hall)
        with self.assertRaises(ValueError):
            self.build()

    def test_reject_incomplete_pixel_history(self):
        write(self.run / "world.pixels.csv", self.pfields, self.people[1:])
        with self.assertRaises(ValueError):
            self.build()

    def test_reject_unknown_building_contributor(self):
        self.building_events[0] = (*self.building_events[0][:10], 99,
                                   *self.building_events[0][11:])
        write(self.run / "world.buildings.csv", self.bfields, self.building_events)
        with self.assertRaises(ValueError):
            self.build()

    def test_reject_building_sample_with_wrong_coordinates(self):
        sample = list(self.building_samples[0])
        sample[5], sample[6] = 0, 1
        self.building_samples[0] = tuple(sample)
        write(self.run / "world.building-samples.csv", self.sfields, self.building_samples)
        with self.assertRaisesRegex(ValueError, "coordinates do not match tile"):
            self.build()

    def test_reject_building_actor_before_birth(self):
        self.building_events[0] = (*self.building_events[0][:10], 3,
                                   *self.building_events[0][11:])
        self.building_events[1] = (*self.building_events[1][:10], 3,
                                   *self.building_events[1][11:])
        write(self.run / "world.buildings.csv", self.bfields, self.building_events)
        with self.assertRaisesRegex(ValueError, "before birth"):
            self.build()

    def test_reject_repairer_after_death(self):
        repaired = list(self.building_events[4])
        repaired[0] = 850
        repaired[15] = 4
        self.building_events[4] = tuple(repaired)
        write(self.run / "world.buildings.csv", self.bfields, self.building_events)
        sample = list(self.building_samples[0])
        sample[15] = 850
        sample[16] = 4
        self.building_samples[0] = tuple(sample)
        write(self.run / "world.building-samples.csv", self.sfields, self.building_samples)
        with self.assertRaisesRegex(ValueError, "after death"):
            self.build()

    def test_reject_missing_building_sample(self):
        write(self.run / "world.building-samples.csv", self.sfields, [])
        with self.assertRaises(ValueError):
            self.build()
    def test_reject_impossible_building_transition(self):
        self.building_events[1] = (*self.building_events[1][:1], "resumed",
                                   *self.building_events[1][2:])
        write(self.run / "world.buildings.csv", self.bfields, self.building_events)
        with self.assertRaises(ValueError):
            self.build()
    def test_accept_empty_building_snapshot(self):
        write(self.run / "world.buildings.csv", self.bfields, [])
        write(self.run / "world.building-samples.csv", self.sfields, [])
        write(self.run / "world.building-counts.csv", ("tick", "site_count"), [(1000, 0)])
        snapshot = self.build()
        self.assertEqual(snapshot["buildings"], [])
        self.assertEqual(snapshot["building_events"], [])
        self.assertEqual(snapshot["summary"]["construction_sites"]["total"], 0)
    def test_same_tick_conflict_and_idempotence(self):
        snapshot = self.build()
        publish(snapshot, self.out)
        original = self.out.read_bytes()
        snapshot["manifest"]["published_at_utc"] = "later"
        publish(snapshot, self.out)
        self.assertEqual(original, self.out.read_bytes())
        snapshot["summary"]["food"] += 1
        with self.assertRaisesRegex(ValueError, "Conflicting publication"):
            publish(snapshot, self.out)
        self.assertEqual(original, self.out.read_bytes())

    def test_reject_different_world(self):
        snapshot = self.build()
        publish(snapshot, self.out)
        old = self.out.read_bytes()
        snapshot["manifest"]["world_id"] = "22222222-2222-4222-8222-222222222222"
        with self.assertRaises(ValueError):
            publish(snapshot, self.out)
        self.assertEqual(old, self.out.read_bytes())
if __name__ == "__main__":
    unittest.main()