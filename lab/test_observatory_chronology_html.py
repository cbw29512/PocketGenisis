"""The chronology presentation must not confuse fiction with evidence."""
import csv
from pathlib import Path
import tempfile
import unittest

from observatory_chronology_html import render_page, publish_html
from observatory_world_events import SPECTRUM, read_world_events


class ChronologyHtmlTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        path = self.folder / "events.csv"
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(SPECTRUM)
            writer.writerows([
                (1, 100, 594, "<script>Neutral</script>", "neutral",
                 0, 0, 12, "neutral", 2, 0, 0),
                (2, 43300, 1, "Falling Star", "catastrophic",
                 4, 3, 1, "reserved_no_effect", 2, 0, 0),
            ])
        self.snapshot = {
            "manifest": {"world_id": "test-world", "rules_revision": "a" * 40,
                         "tick": 86400},
            "world_events": read_world_events(path, "test-world", 86400, 43200),
        }

    def test_page_separates_fiction_and_fact(self):
        page = render_page(self.snapshot)
        self.assertIn("&lt;script&gt;Neutral&lt;/script&gt;", page)
        self.assertNotIn("<script>", page)
        self.assertIn("Fictional folklore — no mechanical effect", page)
        self.assertIn(self.snapshot["world_events"][0]["folklore"]["text"], page)
        self.assertIn("Reserved event; no effect executed.", page)
        self.assertEqual(page.count("<aside>"), 1)
        self.assertEqual(page, render_page(self.snapshot))

    def test_page_range(self):
        second = render_page(self.snapshot, 2, 1)
        self.assertIn("Falling Star", second)
        self.assertNotIn("Neutral", second)
        self.assertNotIn("<aside>", second)
        self.assertIn("No evaluated annual events", render_page(self.snapshot, 3, 1))
        for first, count in ((0, 1), (1, 0), (1, 101)):
            with self.assertRaises(ValueError):
                render_page(self.snapshot, first, count)

    def test_missing_and_empty_evidence(self):
        self.snapshot["world_events"] = None
        self.assertIn("Annual event evidence unavailable", render_page(self.snapshot))
        self.snapshot["world_events"] = []
        self.assertIn("No evaluated annual events", render_page(self.snapshot))

    def test_invalid_folklore_rejected(self):
        self.snapshot["world_events"][1]["folklore"] = self.snapshot["world_events"][0]["folklore"]
        with self.assertRaises(ValueError):
            render_page(self.snapshot)

    def test_publish(self):
        output = self.folder / "chronology.html"
        page = render_page(self.snapshot)
        publish_html(page, output)
        self.assertEqual(output.read_text(encoding="utf-8"), page)
        with self.assertRaises(ValueError):
            publish_html(page, self.folder / "wrong.json")
        self.assertEqual(output.read_text(encoding="utf-8"), page)


if __name__ == "__main__":
    unittest.main()
