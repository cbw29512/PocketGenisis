import csv
import tempfile
import unittest
from pathlib import Path
from audit_carrying import FIELDS, audit, paid_rows
class CarryingTest(unittest.TestCase):
    def test_real_stock_and_forged_receipts(self):
        with tempfile.TemporaryDirectory() as path:
            root=Path(path)
            stock="tick,kind,tile,remaining,made,trips\n0,boundary,0,0,0,0\n2,boundary,0,0,1,1\n2,stock,21,7,1,1\n"
            services="tick,portable_gathered_food\n0,0\n2,2\n"
            (root/"seed-1.carrying-stocks.csv").write_text(stock)
            (root/"seed-1.services.csv").write_text(services)
            first=(1,3,4,1,1,0,0,1,20,21,5,0,8,1,4,30,30,0,3)
            second=(2,3,4,1,1,1,2,2,20,21,5,8,7,0,3,30,28,0,3)
            def write(*r):
                with (root/"seed-1.carrying-work.csv").open("w",newline="") as f:
                    w=csv.writer(f);w.writerow(FIELDS);w.writerows(r)
            info=dict(carrying_version="1",requested_seed="1")
            write(first,second)
            self.assertEqual(audit([(0,2,root)],info)["deliveries"],1)
            self.assertEqual(list(paid_rows(root,"seed-1")),[(1,3,21),(2,3,21)])
            for col,bad in ((8,22),(12,8),(16,29),(6,1),(9,24),(18,2)):
                row=list(second);row[col]=bad;write(first,row)
                with self.assertRaises(ValueError):audit([(0,2,root)],info)
            write(first,second)
            (root/"seed-1.carrying-stocks.csv").write_text(stock.replace("2,stock,21,7","2,stock,20,7"))
            with self.assertRaises(ValueError):audit([(0,2,root)],info)
