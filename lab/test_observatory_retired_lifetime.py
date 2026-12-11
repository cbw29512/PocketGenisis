"""The unified release audit must compare all retired deaths, not just counts."""
import csv
import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from audit_retired_lifetime_prefix import reconcile_deaths
from observatory_live_checkpoint import fnv1a
from observatory_retired_history import CAPACITY, HEADER, MAGIC, RECORD_SIZE, TAIL, VERSION


class RetiredLifetimeTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / "checkpoint").mkdir()
        self.archive = self.root / "checkpoint" / "lab-history-0.pglh"
        self.seg = self.root / "segment"
        self.seg.mkdir()
        self.info = {"requested_seed": "1", "conflict_runtime_version": "5"}
        self.checkpoint = {"external_deaths": "2", "resident_deaths": "1",
                           "profile_identity": "123", "accepted_seed": "42",
                           "next_pixel_id": "7", "tick": 100,
                           "external_death_causes": ["0", "1"] + ["0"]*6 + ["1", "0", "0"]}
        self.records = [(3, 60, 2, 0, 0), (4, 60, 9, 37, 1)]
        self.csv = [(60, "death", 3, 2, "", ""),
                    (60, "death", 4, 9, "37", "hazard"),
                    (80, "death", 5, 2, "", "")]
        self.write_archive()
        self.write_csv()

    def write_archive(self):
        encoded = bytearray(len(self.records)*RECORD_SIZE)
        for index, (ident, tick, cause, event, kind) in enumerate(self.records):
            at = index*RECORD_SIZE
            struct.pack_into("<Q", encoded, at, ident)
            TAIL.pack_into(encoded, at+RECORD_SIZE-TAIL.size, tick, cause, event, kind)
        self.checkpoint["external_history_fingerprint"] = str(fnv1a(encoded))
        data = HEADER.pack(MAGIC, *VERSION, CAPACITY, 123, 42, 0, len(self.records))+encoded
        self.archive.write_bytes(data+struct.pack("<I", zlib.crc32(data)))

    def write_csv(self):
        with (self.seg / "seed-1.pixels.csv").open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(("tick", "event", "pixel_id", "death_cause", "death_event_id", "death_event_kind"))
            writer.writerows(self.csv)

    def replay(self):
        return reconcile_deaths(self.root, [(0, 100, self.seg)], self.info, self.checkpoint)

    def test_ordered_same_tick_deaths_and_resident_tail(self):
        # A future retirement file can exist before checkpoint publication.
        (self.archive.parent / "lab-history-2.pglh").write_bytes(b"pending")
        result = self.replay()
        self.assertEqual(result["retired_deaths_matched"], 2)
        self.assertEqual(result["resident_deaths_counted"], 1)
        self.csv.pop()
        self.write_csv()
        with self.assertRaisesRegex(ValueError, "resident tail"):
            self.replay()

    def test_reject_even_when_archive_counts_and_fingerprint_are_valid(self):
        self.records[1] = (4, 60, 9, 38, 1)
        self.write_archive()
        with self.assertRaisesRegex(ValueError, "disagrees with Pixel event ledger"):
            self.replay()

    def test_reject_missing_archive_even_when_csv_is_valid(self):
        self.archive.unlink()
        with self.assertRaises(FileNotFoundError):
            self.replay()

    def test_reject_archive_fingerprint_after_last_record(self):
        self.checkpoint["external_history_fingerprint"] = "0"
        with self.assertRaisesRegex(ValueError, "checkpoint prefix"):
            self.replay()
