import unittest
import csv
from pathlib import Path
from tempfile import TemporaryDirectory

from audit_material_handoffs import MaterialLocations, ordered_assemblies
from audit_protective_work import FIELDS, COUNTERS, delta, receipts
from audit_material_tools import FIELDS as TOOL_FIELDS

class MaterialHandoffsTest(unittest.TestCase):
    def test_conserved_transfer(self):
        ledger = MaterialLocations()
        ledger.change(101, 2, 0)
        ledger.change(102, 0, 1)
        ledger.transfer((5, 3, 4, 1, 101, 102, 2, 1))
        self.assertEqual(ledger.stock, {101: (1, 0), 102: (1, 1)})
        with self.assertRaises(ValueError):
            ledger.transfer((6, 3, 4, 1, 101, 102, 1, 0))
        ledger.change(102, -1, -1)
        self.assertEqual(ledger.stock, {101: (1, 0)})

    def test_protective_local_order_and_loss(self):
        # Shared tool stream records protective work before civilian
        # assembly. Reversing them would falsify the starting stock.
        with TemporaryDirectory() as temp:
            folder = Path(temp)
            def write(name, fields, data):
                with (folder / ("seed-1." + name + ".csv")).open("w", newline="") as out:
                    writer = csv.DictWriter(out, fieldnames=fields)
                    writer.writeheader()
                    writer.writerows(data)
            trial = dict(zip(FIELDS, (5, 3, 7, 101, 1, 0, 500, 700, 6,
                                      0, 1, 10, 2, 2, 3, 3, 2, 2, 8, 7,
                                      "0:1:2:3:4:5:6:7:8:10")))
            write("protective-work", FIELDS, [trial])
            fields = ("tick", "actor_id", "community_id", "tile")
            write("clothing-work", fields, [dict(zip(fields, (5, 4, 7, 101)))])
            write("material-tools", TOOL_FIELDS, [
                dict(zip(TOOL_FIELDS, (5, 3, 7, 101, "use", 4, 4, 8, 7))),
                dict(zip(TOOL_FIELDS, (5, 4, 7, 101, "use", 4, 4, 7, 6)))])
            events = list(ordered_assemblies(folder, "seed-1"))
            self.assertEqual([e[2] if isinstance(e[2], int) else e[2]["actor_id"]
                              for e in events], [3, 101])
            ledger = MaterialLocations("2")
            ledger.change(101, 3, 3)
            ledger.protective(events[0][2])
            ledger.change(events[1][2], -1, -1)
            self.assertEqual(ledger.stock, {101: (1, 1)})
            self.assertEqual(delta(events[0][2]), dict(zip(COUNTERS, (1, 0, 0, 0, 1, 1))))
            with self.assertRaises(ValueError):
                ledger.protective(events[0][2])
            (folder / "seed-1.protective-work.csv").unlink()
            with self.assertRaises(ValueError):
                list(receipts(folder, "seed-1", required=True))
            with self.assertRaises(ValueError):
                list(ordered_assemblies(folder, "seed-1"))

    def test_route_intermediate_stock_and_forgery(self):
        ledger = MaterialLocations("2")
        ledger.change(101, 2, 0)
        ledger.change(104, 0, 1)
        ledger.transfer((5, 3, 4, 1, 101, 102, 2, 1, 104, 0))
        ledger.transfer((6, 3, 4, 1, 102, 103, 1, 0, 104, 0))
        with self.assertRaises(ValueError):
            ledger.transfer((7, 3, 4, 1, 103, 104, 1, 0, 104, 1))
        ledger.transfer((7, 3, 4, 1, 103, 104, 1, 0, 104, 0))
        self.assertEqual(ledger.stock, {101: (1, 0), 104: (1, 1)})

if __name__ == "__main__":
    unittest.main()
