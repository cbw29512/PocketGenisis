"""Segment evidence must be merged by numeric tick, never filename text."""
import tempfile
import unittest
from pathlib import Path

from check_building_resume_evidence import segments


class BuildingResumeSegmentOrderTest(unittest.TestCase):
    def test_segments_sort_by_numeric_start_end_and_attempt(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            folder = root / "segments"
            folder.mkdir()
            names = (
                "segment-1000-1100-0.segment",
                "segment-900-1000-0.segment",
                "segment-20-100-0.segment",
                "segment-900-1000-1.segment",
            )
            for name in names:
                (folder / name).mkdir()
            actual = [path.name for path in segments(root)]
            self.assertEqual(actual, [
                "segment-20-100-0.segment",
                "segment-900-1000-0.segment",
                "segment-900-1000-1.segment",
                "segment-1000-1100-0.segment",
            ])

    def test_rejects_malformed_segment_names(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "segments"
            folder.mkdir()
            (folder / "segment-not-a-tick.segment").mkdir()
            with self.assertRaisesRegex(ValueError, "Invalid committed segment name"):
                segments(Path(temporary))


if __name__ == "__main__":
    unittest.main()
