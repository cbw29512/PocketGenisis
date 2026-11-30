"""Local gateway follower regression tests; no hardware required."""
import tempfile
import unittest
from pathlib import Path

from website.test_trial_export import WORLD, frame
from website.trial_follower import TrialFollower, STALE_SECONDS


class FollowerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "serial.log"
        self.path.touch()
        self.now = 0
        self.follower = TrialFollower(self.path, WORLD, clock=lambda: self.now)

    def append(self, lines):
        with self.path.open("a", encoding="utf-8") as stream:
            stream.write("\n".join(lines) + "\n")

    def advanced(self):
        # The two living records and frame boundary advance together.
        return [line.replace("43200,43,43200", "43201,43,43200")
                if i == 0 else line.replace(",43200,", ",43201,")
                if i in (1, 2) else "PIXEL_FRAME_END_V1,43201"
                if i == 5 else line for i, line in enumerate(frame())]

    def test_backlog_not_fresh_and_advance_then_stale(self):
        self.append(frame())
        self.assertEqual(self.follower.poll()["status"], "stale")
        self.append(self.advanced())
        self.assertEqual(self.follower.poll()["status"], "observed")
        self.now += STALE_SECONDS
        self.assertEqual(self.follower.poll()["status"], "stale")

    def test_partial_and_reboot_never_replace_last_view(self):
        self.append(frame())
        self.follower.poll()
        self.append(self.advanced()[:-1])
        status = self.follower.poll()
        self.assertEqual(status["snapshot"]["tick"], "43200")
        self.assertEqual(status["status"], "stale")
        self.append(["TRIAL_AUTO_START seed=43", *frame()])
        self.assertEqual(self.follower.poll()["status"], "stale")
        self.assertTrue(self.follower.blocked)

    def test_truncation_blocks_session(self):
        self.append(frame())
        self.follower.poll()
        self.path.write_text("")
        self.follower.poll()
        self.assertTrue(self.follower.blocked)

    def test_split_line_is_not_consumed_early(self):
        self.append(frame()[:-1])
        with self.path.open("ab") as stream:
            stream.write(b"PIXEL_FRAME_END_V1,43")
        self.assertIsNone(self.follower.poll()["snapshot"])
        with self.path.open("ab") as stream:
            stream.write(b"200\n")
        self.assertEqual(self.follower.poll()["snapshot"]["tick"], "43200")


if __name__ == "__main__":
    unittest.main()
