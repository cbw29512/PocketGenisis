import tempfile
import unittest
from pathlib import Path
from uuid import uuid4

from website.annual_publisher import Archive


class AnnualPublisherTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.world = uuid4()
        self.archive = Archive(Path(self.tmp.name) / "annual.sqlite", self.world)
        self.addCleanup(self.archive.db.close)

    def report(self, tick):
        return {"world_id": str(self.world), "is_test": True,
                "tick": str(tick), "ticks_per_year": "43200"}

    def test_publish_only_when_year_advances(self):
        self.assertTrue(self.archive.observe(self.report(50)))
        self.assertFalse(self.archive.observe(self.report(43199)))
        self.assertTrue(self.archive.observe(self.report(43215)))
        self.assertFalse(self.archive.observe(self.report(43000)))
        self.assertTrue(self.archive.observe(self.report(129600)))
        rows = self.archive.db.execute("SELECT year FROM reports ORDER BY year").fetchall()
        self.assertEqual(rows, [(0,), (1,), (3,)])

    def test_failed_upload_stays_queued(self):
        self.archive.observe(self.report(43200))
        def fail(body):
            raise OSError("offline")
        with self.assertRaises(OSError):
            self.archive.flush(fail)
        self.assertEqual(self.archive.db.execute("SELECT sent FROM reports").fetchone()[0], 0)
        self.archive.flush(lambda body: {"status": "already_published", "year": "1"})
        self.assertEqual(self.archive.db.execute("SELECT sent FROM reports").fetchone()[0], 1)

    def test_world_mismatch(self):
        with self.assertRaises(ValueError):
            self.archive.observe({**self.report(0), "world_id": str(uuid4())})


if __name__ == "__main__":
    unittest.main()
