"""Presentation tests. No network and no simulation."""
import json
import tempfile
import unittest
from pathlib import Path

from render import publish, render

BLOCKER = (
    "The authoritative engine does not emit an apocalypse or civilization-collapse event. "
    "A census can report zero living mortals, but that census is not an apocalypse, has no "
    "separate cause, duration, survivor list, or recovery, and must not be counted as one."
)


def event(**overrides):
    row = {
        "ordinal": "1", "category": "technology", "kind": "discovered", "tick": "62",
        "subject_id": "1", "source": "discovery.event", "capture": "live", "parent_ids": [],
        "birth_tick": None, "death_cause": None, "fatal_at_birth": False,
        "personality_at_capture": None, "purpose_at_capture": None, "x": None, "y": None,
        "technology_index": "1", "technology_name": "Stone tools", "building_kind": None,
        "building_name": None, "tile": None, "meteoritic_iron_delivered": None,
        "food_lost": None, "wood_lost": None,
        "unsupported": ["technology_level_on_emitted_event", "technology_costs_on_emitted_event"],
    }
    row.update(overrides)
    return row


def pixel(**overrides):
    row = {
        "pixel_id": "3", "founder": False, "parent_ids": ["1", "2"], "birth_tick": "62",
        "birth_event": "7", "death_tick": "162", "death_cause": "old_age", "death_event": "8",
        "fatal_at_birth": False, "survival": "deceased", "display_name": "Mira Jr. #3",
        "name_status": "name_v1", "history_incomplete": False, "snapshot_tick": "162",
        "purpose_at_last_observation": "none",
        "personality_at_first_capture": [1, 2, 3, 4, 5, 6], "personality_first_tick": "62",
        "personality_at_last_observation": [1, 2, 3, 4, 5, 6], "personality_last_tick": "162",
        "location_at_last_observation": {"x": "50", "y": "30"},
        "unsupported": ["personality_change_events", "career_history", "skill_history", "mortal_attribute_scores"],
    }
    row.update(overrides)
    return row


def document():
    return {
        "schema_version": 1,
        "schema_id": "pocketgenesis.history.v1",
        "binding": {
            "world_id": "11111111-1111-4111-8111-111111111111",
            "seed": "43", "rules_label": "host-lab", "world_kind": "experimental",
        },
        "coverage": {
            "attached_tick": "0", "through_tick": "162", "ticks_per_year": "43200",
            "continuous_from_founding": False, "history_scope": "resident_and_observed",
            "all_time": False,
            "gaps": [{
                "code": "attached_after_founding", "detail": "Earlier events were not observed.",
                "tick": "0", "first_id": "0", "last_id": "0",
            }],
        },
        "apocalypse": {"status": "not_emitted_by_engine", "blocker": BLOCKER},
        "engine_gaps": ["apocalypse_or_collapse_events", "pixel_of_year_ranking_rule"],
        "census": {"available": False, "classification": "census", "reason": "no population observation"},
        "events": [
            event(),
            event(ordinal="9", category="catastrophe", kind="fragment", tick="12960000",
                  subject_id="0", source="exceptional.event", technology_index=None,
                  technology_name=None, tile="10", x="10", y="0",
                  meteoritic_iron_delivered="4", food_lost=None, wood_lost="0",
                  unsupported=["catastrophe_casualties", "catastrophe_duration",
                               "catastrophe_survivors", "catastrophe_knowledge_loss",
                               "catastrophe_recovery"]),
        ],
        "pixels": [
            pixel(pixel_id="1", founder=True, parent_ids=["0", "0"], birth_tick="0",
                  birth_event=None, death_tick=None, death_cause=None, death_event=None,
                  survival="alive_at_last_observation", display_name="Aven #1",
                  snapshot_tick="162"),
            pixel(),
        ],
        "hall_of_fame": {
            "available": True, "all_time": False, "history_scope": "resident_and_observed",
            "entries": [{
                "category": "first_discovery", "pixel_id": "1", "display_name": "Aven #1",
                "event_tick": "62", "age_ticks": None, "achievement": "Stone tools",
                "evidence_ordinal": "1", "evidence_source": "discovery.event",
            }, {
                "category": "longest_completed_lifespan", "pixel_id": "3",
                "display_name": "Mira Jr. #3", "event_tick": "162", "age_ticks": "100",
                "achievement": "Longest completed mortal lifespan",
                "evidence_ordinal": "8", "evidence_source": "world.archive",
            }],
            "unavailable": [{
                "category": "pixel_of_year",
                "reason": "Pixel of the Year has no owner-approved ranking rule. The category is unavailable and is not scored.",
            }],
        },
    }


class SiteTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.site = self.root / "site"
        render(document(), self.site)

    def text(self, name):
        return (self.site / name).read_text(encoding="utf-8")

    def test_pages_are_read_only(self):
        for path in self.site.rglob("*.html"):
            page = path.read_text(encoding="utf-8")
            for forbidden in ("<form", "<script", "contenteditable", "fetch(", "XMLHttpRequest", "method="):
                self.assertNotIn(forbidden, page, path.name)
            self.assertIn("cannot change the simulation", page)
            self.assertIn("overflow-wrap: anywhere", (self.site / "style.css").read_text(encoding="utf-8"))

    def test_missing_values_are_not_zero(self):
        index = self.text("index.html")
        self.assertIn("Census: Unavailable", index)
        self.assertNotIn("0 living mortals", index)
        self.assertIn("not_emitted_by_engine", index)
        self.assertIn(BLOCKER, index)
        self.assertNotIn("0 apocalypse", index.lower())
        technology = self.text("technology.html")
        self.assertIn("technology_level_on_emitted_event: Unavailable", technology)
        self.assertNotIn("Level: 0", technology)
        falls = self.text("catastrophes.html")
        self.assertIn("Food lost: Unavailable", falls)
        self.assertIn("Wood lost: 0 units", falls)
        self.assertIn("catastrophe_casualties: Unavailable", falls)
        self.assertIn("Attachment was after founding", falls)
        hall = self.text("hall.html")
        self.assertIn("data-label=\"Age\">Unavailable", hall)
        self.assertIn("Stone tools", hall)
        self.assertIn("pixel_of_year", hall)
        self.assertIn("100 ticks (0 years and 100 ticks)", hall)

    def test_dead_pixel_page_remains(self):
        page = self.text("pixels/3.html")
        self.assertIn("Deceased", page)
        self.assertIn("Mira Jr. #3", page)
        self.assertIn("old_age", page)
        self.assertIn("100 ticks", page)
        self.assertIn("career_history: Unavailable", page)
        self.assertIn("(50, 30)", page)
        self.assertNotIn("impact", page.lower())
        self.assertIn('href="1.html"', page)
        self.assertIn("Aven #1", self.text("pixels/1.html"))
        self.assertIn("no mortal lifespan", self.text("pixels/1.html"))

    def test_publish_keeps_the_previous_world(self):
        output = self.root / "archive.json"
        publish(document(), output)
        original = output.read_bytes()
        other = document()
        other["binding"]["world_id"] = "22222222-2222-4222-8222-222222222222"
        with self.assertRaises(ValueError):
            publish(other, output)
        self.assertEqual(output.read_bytes(), original)
        older = document()
        older["coverage"]["through_tick"] = "10"
        with self.assertRaises(ValueError):
            publish(older, output)
        self.assertEqual(output.read_bytes(), original)
        newer = document()
        newer["coverage"]["through_tick"] = "200"
        publish(newer, output)
        self.assertEqual(json.loads(output.read_text())["coverage"]["through_tick"], "200")

    def test_official_publication_is_rejected(self):
        payload = document()
        payload["binding"]["world_kind"] = "official"
        with self.assertRaises(ValueError):
            render(payload, self.root / "rejected")

    def test_engine_export_when_present(self):
        exported = Path("/tmp/pocketgenesis-history.json")
        if not exported.exists():
            self.skipTest("engine export was not produced in this process")
        payload = json.loads(exported.read_text(encoding="utf-8"))
        target = self.root / "engine-site"
        render(payload, target)
        index = (target / "index.html").read_text(encoding="utf-8")
        dead = next(pixel for pixel in payload["pixels"] if pixel["survival"] == "deceased")
        page = (target / "pixels" / f"{dead['pixel_id']}.html").read_text(encoding="utf-8")
        self.assertIn("Deceased", page)
        self.assertIn(dead["display_name"], page)
        self.assertNotIn("<form", index)
        self.assertIn("not_emitted_by_engine", index)
        self.assertTrue((target / "hall.html").exists())


if __name__ == "__main__":
    unittest.main()
