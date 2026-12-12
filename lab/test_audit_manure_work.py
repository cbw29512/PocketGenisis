import csv
import tempfile
import unittest
from pathlib import Path
from audit_manure_work import receipts, STOCK

class ManureDemandTest(unittest.TestCase):
    def test_deficit_bounded_collection_and_recovery(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            path = root / "seed-1.manure-work.csv"
            fields = ["tick", "actor_id", "role_id", "community_id", "retained_level",
                      "tile", "task", *(f"{k}_{side}" for k in STOCK for side in ("before", "after"))]
            def write(task, amount):
                a = dict(zip(STOCK, (4, 0, 4, 0, 0, 36)))
                b = a.copy()
                b["carried"] = amount
                if task == 1:
                    b["stored"] -= amount
                else:
                    b["burden"] -= amount
                    b["recovered"] += amount
                row = dict(zip(fields[:7], (1, 3, 5, 1, 1, 10, task)))
                row.update({f"{k}_before": a[k] for k in STOCK})
                row.update({f"{k}_after": b[k] for k in STOCK})
                with path.open("w", newline="") as stream:
                    writer = csv.DictWriter(stream, fieldnames=fields)
                    writer.writeheader(); writer.writerow(row)
            for task in (1, 3):
                write(task, 1)
                self.assertEqual(len(list(receipts(root, "seed-1", "3"))), 1)
                with self.assertRaises(ValueError):
                    list(receipts(root, "seed-1", "2"))
                write(task, 4)
                self.assertEqual(len(list(receipts(root, "seed-1", "2"))), 1)
                with self.assertRaises(ValueError):
                    list(receipts(root, "seed-1", "3"))

if __name__ == "__main__":
    unittest.main()
