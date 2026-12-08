"""Concurrent construction receipt replay, not a statistical world run."""
import csv
import tempfile
import unittest
from pathlib import Path

from audit_construction_tools import ConstructionToolAudit, EVENT, WORK, SAMPLE


class ConstructionToolAuditTest(unittest.TestCase):
    def test_concurrent_sites_and_forged_cost(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)

            def write(name, fields, values):
                with (folder / f"seed-1.{name}.csv").open("w", newline="") as stream:
                    out = csv.writer(stream)
                    out.writerow(fields)
                    out.writerows(values)

            write("buildings", EVENT, [(1, "started", 1, 101, 3, 0, 20),
                                        (2, "started", 2, 102, 4, 0, 20)])
            work = []
            for tick in (3, 4, 5, 6, 7):
                for actor, tile in ((3, 101), (4, 102)):
                    before = min(tick-3, 3)
                    after = before+1 if tick < 6 else 3 if tick == 6 else 5
                    work.append((tick, actor, 7, tile, "stone_tools", 1, 1,
                                 before, after, 10 if tick <= 6 else 9,
                                 9 if tick >= 6 else 10,
                                 8 if tick == 7 else 0,
                                 8 if tick == 6 else 7 if tick == 7 else 0,
                                 "deterministic_transaction"))
            write("technology-tool-work", WORK, work)
            write("building-samples", SAMPLE,
                  [(7, 1, 101, 5, 20, "building", 3, 7, 7, 1, 1),
                   (7, 2, 102, 5, 20, "building", 4, 7, 7, 1, 1)])
            write("building-counts", ("tick", "site_count"), [(0, 0), (7, 2)])
            replay = ConstructionToolAudit()
            replay.segment(folder, "seed-1", 0, 7)
            self.assertEqual(replay.totals, {"actions": 10, "work": 10, "stone": 2, "assisted": 2,
                                             "manual_actions_replaced": 2, "tool_setup_actions": 2,
                                             "net_labor_saved": 0})
            forged = list(work)
            row = list(forged[6])
            row[10] = row[9]  # Free craft stone.
            forged[6] = row
            write("technology-tool-work", WORK, forged)
            with self.assertRaisesRegex(ValueError, "benefit or cost"):
                ConstructionToolAudit().segment(folder, "seed-1", 0, 7)
