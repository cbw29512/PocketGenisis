"""Nonempty protective production evidence regression (abstract units only)."""
import csv
import tempfile
import unittest
from pathlib import Path
from audit_equipment_production import FIELDS, receipts
from audit_material_handoffs import MaterialLocations
from audit_material_tools import MaterialTools


class ProtectiveReceiptTest(unittest.TestCase):
    def test_production_and_corruption(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "seed.equipment-production.csv"
            record = (2, 7, 1, 9, 1, 1, 101, 2, 2, 8, 7)
            def write(fields, data, name):
                with (root / name).open("w", newline="") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(fields)
                    writer.writerows(data)
            write(FIELDS, [record], path.name)
            self.assertEqual(list(receipts(root, "seed")), [record])
            for name in ("material-work", "clothing-work", "cordage-work"):
                write(("tick", "tile"), [], f"seed.{name}.csv")
            from audit_material_handoffs import HANDOFF, LOCATION
            write(HANDOFF, [], "seed.material-handoffs.csv")
            write(LOCATION, [(1,"boundary",0,0,0),(1,"stock",101,2,2),
                             (2,"boundary",0,0,0),(2,"stock",101,1,1)],
                  "seed.material-locations.csv")
            location = MaterialLocations()
            location.stock = {101:(2,2)}
            location.segment(root,"seed",1,2,True)
            self.assertEqual(location.stock, {101:(1,1)})
            from audit_material_tools import FIELDS as TOOL_FIELDS, STOCK
            write(TOOL_FIELDS, [], "seed.material-tools.csv")
            write(("tick","actor_id","tile","community_id"), [], "seed.clothing-work.csv")
            write(STOCK, [(1,"boundary",0,0,1,0),(1,"stock",101,8,0,0),
                          (2,"boundary",0,0,1,1),(2,"stock",101,7,0,0)],
                  "seed.material-tool-stocks.csv")
            tools = MaterialTools()
            tools.crafted = 1
            tools.stock = {101:8}
            tools.segment(root,"seed",1,2,True)
            self.assertEqual(tools.used,1)
            self.assertEqual(tools.stock,{101:7})
            write(FIELDS,[record[:-1]+(8,)],path.name)
            with self.assertRaises(ValueError):
                list(receipts(root,"seed"))
            write(FIELDS,[record,record],path.name)
            with self.assertRaises(ValueError):
                list(receipts(root,"seed"))
            mixed = FIELDS + ("equipment_kind",)
            write(mixed,[record+(1,)],path.name)
            self.assertEqual(list(receipts(root,"seed","2")), [record+(1,)])
            with self.assertRaises(ValueError):
                list(receipts(root,"seed","1"))
            write(mixed,[record+(3,)],path.name)
            with self.assertRaises(ValueError):
                list(receipts(root,"seed","2"))


if __name__ == "__main__":
    unittest.main()
