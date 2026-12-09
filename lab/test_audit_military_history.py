"""Check committed military archive framing across resumptions."""
import csv
import tempfile
import unittest
from pathlib import Path

from audit_military_history import INITIAL, KINDS, extend, segment


class MilitaryHistoryAuditTests(unittest.TestCase):
    def test_delta_continuity_and_tampering(self):
        previous = dict.fromkeys(KINDS, (0, INITIAL))
        payload = b"\x01\x02"
        digest = extend(INITIAL, payload)
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "history.csv"

            def write(start, end, before, records):
                with file.open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(("tick", "kind", "event", "index", "hash", "payload"))
                    for kind in KINDS:
                        writer.writerow((start, kind, "boundary", *before[kind], ""))
                    for kind in KINDS:
                        n, h = before[kind]
                        if kind in records:
                            n += 1
                            h = extend(h, records[kind])
                            writer.writerow((end, kind, "record", n, h, records[kind].hex()))
                        writer.writerow((end, kind, "boundary", n, h, ""))

            write(0, 1, previous, {"production": payload})
            after = segment(file, 0, 1, previous)
            self.assertEqual(after["production"], (1, digest))
            write(1, 2, after, {})
            self.assertEqual(segment(file, 1, 2, after), after)
            with self.assertRaises(ValueError):
                segment(file, 1, 2, previous)
            write(0, 1, previous, {"production": payload})
            file.write_text(file.read_text().replace(",0102", ",0103"))
            with self.assertRaises(ValueError):
                segment(file, 0, 1, previous)
            write(0, 1, previous, {"deployment": payload})
            with self.assertRaises(ValueError):
                segment(file, 0, 1, previous)


if __name__ == "__main__":
    unittest.main()
