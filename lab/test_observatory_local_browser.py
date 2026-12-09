"""Bounded route admission and pinned historical navigation."""
import unittest
from pathlib import Path
from unittest.mock import patch

from observatory_local_browser import route

ROOT = Path("/not-served")
WORLD = "11111111-1111-4111-8111-111111111111"


class LocalBrowserTest(unittest.TestCase):
    def test_pinned_history_and_rejections(self):
        checkpoint = dict(tick=300, next_pixel_id="5", accepted_seed="42",
                          profile_identity="123", source_revision="a"*40)
        result = dict(identity=dict(pixel_id="3", name_v1="Pixel #3", parent1="1",
                                    parent2="2", birth_tick="5"),
                      checkpoint_tick=200, origin_event="birth", death_tick=170,
                      death_cause="dehydration", last_observed_tick=170,
                      coverage="recorded", matched_rows=4, table="pixels",
                      records=[], next_offset=2, **{k: checkpoint[k] for k in
                          ("accepted_seed", "profile_identity", "source_revision")})
        with (patch("observatory_local_browser.committed_checkpoint", return_value=checkpoint),
              patch("observatory_local_browser.query", return_value=result) as reader):
            page = route(ROOT, WORLD, "/pixel?id=3&through=200&limit=2")
            reader.assert_called_once_with(ROOT, 200, 3, "pixels", offset=0, limit=2)
            self.assertIn("dehydration", page)
            self.assertIn("id=1&amp;through=200", page)
            self.assertIn("offset=2", page)
            for target in ("/pixel?id=3&through=301", "/pixel?id=3&id=4",
                           "/pixel?id=3&limit=101", "/pixel?id=3&table=unknown"):
                with self.assertRaises(ValueError):
                    route(ROOT, WORLD, target)
            with self.assertRaises(LookupError):
                route(ROOT, WORLD, "/checkpoint/full-world.pglf")
            with self.assertRaises(ValueError):
                route(ROOT, WORLD, "http://other/pixel?id=3")


if __name__ == "__main__":
    unittest.main()
