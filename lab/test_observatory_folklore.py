"""Observer-only folklore must be repeatable, diverse and visibly fictional."""
import unittest
from unittest.mock import patch

from observatory_folklore import ANIMALS, LOCATIONS, INCIDENTS, render_sentence, story


class FolkloreTest(unittest.TestCase):
    def test_catalogs(self):
        for catalog in (ANIMALS, LOCATIONS, INCIDENTS):
            self.assertEqual(len(catalog), 100)
            self.assertEqual(len(set(catalog)), 100)

    def test_determinism_and_diversity(self):
        one = story("world-1", 1, 594)
        self.assertEqual(one, story("world-1", 1, 594))
        self.assertEqual(one["kind"], "fictional_folklore")
        self.assertIs(one["mechanical_effect"], False)
        self.assertTrue(one["text"].endswith("."))
        variants = {story("world-1", y, 594)["text"] for y in range(1, 501)}
        self.assertGreater(len(variants), 490)
        self.assertNotEqual(one, story("world-2", 1, 594))
        for y in range(1, 1001):
            self.assertTrue(all(1 <= n <= 100 for n in
                                story("world-1", y, 594)["dice"].values()))

    def test_three_draws_and_sentence_structure(self):
        with patch("observatory_folklore.face", side_effect=(2, 1, 3)) as draw:
            result = story("world-1", 1, 594)
        self.assertEqual(draw.call_count, 3)
        self.assertEqual(result["dice"], {"animal": 2, "location": 1, "incident": 3})
        self.assertEqual(result["text"],
                         "Near the moonlit meadow, a fox challenged a pebble to a staring contest.")
        self.assertEqual(render_sentence(8, 2, 1),
                         "A deer held a debate with its own shadow beside the moonlit riverbank.")
        self.assertIn("an otter", render_sentence(4, 1, 1))
        self.assertTrue(render_sentence(4, 2, 1).startswith("An otter "))

    def test_invalid_face(self):
        for face in (0, 1, 100, 901, 1000, 1001):
            with self.assertRaises(ValueError):
                story("world-1", 1, face)
        with self.assertRaises(ValueError):
            story("", 1, 594)
        with self.assertRaises(ValueError):
            story("world-1", 0, 594)


if __name__ == "__main__":
    unittest.main()
