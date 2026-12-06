"""Coverage must count every field without filling in unobserved values."""
import tempfile
import unittest
from pathlib import Path

from audit_statistic_coverage import coverage, scan_csv, PIXEL_REQUIRED, WORLD_REQUIRED


class CoverageTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def write(self, folder, name, header, rows):
        import csv
        folder.mkdir(exist_ok=True)
        path = folder / name
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(header)
            writer.writerows(rows)
        return path

    def test_every_field_and_missing_values(self):
        path = self.write(self.root, "data.csv", ["a", "b", "new_stat"],
                          [["0", "", "-5"], ["10", "word", "7"]])
        report = scan_csv(path)
        self.assertEqual(set(report["fields"]), {"a", "b", "new_stat"})
        self.assertEqual(report["fields"]["a"]["minimum_integer"], 0)
        self.assertEqual(report["fields"]["b"]["empty"], 1)
        self.assertEqual(report["fields"]["new_stat"]["minimum_integer"], -5)
        self.assertEqual(report["fields"]["new_stat"]["maximum_integer"], 7)

    def test_missing_table_and_schema_drift(self):
        for bad in (["x", "x"], ["x", ""]):
            path = self.write(self.root, "bad.csv", bad, [])
            with self.assertRaises(ValueError):
                scan_csv(path)
        path = self.write(self.root, "data.csv", ["a"], [["1"]])
        report = scan_csv(path)
        self.write(self.root, "data.csv", ["b"], [["1"]])
        with self.assertRaises(ValueError):
            scan_csv(path, report)
        with self.assertRaises(ValueError):
            coverage([(0, 1, self.root)], "seed-1")

    def test_prefix_includes_extra_evidence_and_empty_headers(self):
        for i in (1, 2):
            folder = self.root / str(i)
            for suffix, fields in (("years", WORLD_REQUIRED), ("pixels", PIXEL_REQUIRED)):
                header = sorted(fields)
                self.write(folder, f"seed-1.{suffix}.csv", header, [["1"] * len(header)])
        self.write(self.root / "1", "seed-1.new-mechanic.csv", ["damage"], [])
        report = coverage([(0, 1, self.root / "1"), (1, 2, self.root / "2")], "seed-1")
        self.assertEqual(report["tables"]["seed-1.pixels.csv"]["rows"], 2)
        extra = report["tables"]["seed-1.new-mechanic.csv"]
        self.assertEqual(extra["segments_missing"], 1)
        self.assertEqual(extra["fields"]["damage"]["coverage"], "no_rows")

    def test_truncated_record_rejected(self):
        path = self.write(self.root, "data.csv", ["a", "b"], [["1"]])
        with self.assertRaises(ValueError):
            scan_csv(path)


if __name__ == "__main__":
    unittest.main()
