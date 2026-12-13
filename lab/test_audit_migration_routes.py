import csv
import tempfile
import unittest
from pathlib import Path
from audit_migration_routes import audit, paid_rows, FIELDS

class RouteTest(unittest.TestCase):
    def test_actual_local_guidance_and_forged_records(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)
            path=folder/"seed-1.migration-routes.csv"
            valid=(10,3,4,1,20,21,40,5,1,60)
            (folder/"seed-1.pixels.csv").write_text("tick,event,pixel_id,remembered_food_tile_plus_one,remembered_water_tile_plus_one\n10,sample,4,0,41\n")
            info=dict(requested_seed="1",map_width="100",map_height="60",migration_routes_version="1")
            def write(*records):
                with path.open("w",newline="") as f:
                    w=csv.writer(f);w.writerow(FIELDS);w.writerows(records)
            write(valid)
            self.assertEqual(audit([(0,10,folder)],info),{"paid_guidance":1,"levels":{"5":1}})
            self.assertEqual(list(paid_rows(folder,"seed-1",100,60)),[(10,3,20)])
            for column,bad in ((0,0),(1,4),(3,0),(4,28),(6,22),(7,0),(8,2),(9,11)):
                row=list(valid);row[column]=bad;write(row)
                with self.assertRaises(ValueError):
                    audit([(0,10,folder)],info)
            write(valid,valid)
            with self.assertRaises(ValueError):
                audit([(0,10,folder)],info)
            write(valid)
            with self.assertRaises(ValueError):
                audit([(0,9,folder)],info)
            (folder/"seed-1.pixels.csv").write_text("tick,event,pixel_id,remembered_food_tile_plus_one,remembered_water_tile_plus_one\n10,sample,4,0,42\n")
            with self.assertRaises(ValueError):
                audit([(0,10,folder)],info)
