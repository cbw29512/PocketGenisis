import tempfile
import unittest
from pathlib import Path
from audit_seasonal_observation import audit,paid_rows,FIELDS,BOOK,YEAR
class SeasonalReplayTest(unittest.TestCase):
    def test_observed_seasons_and_store_snapshot(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);a=root/"a";b=root/"b";a.mkdir();b.mkdir()
            prefix="seed-1";autumn=YEAR//2;winter=3*YEAR//4
            info=dict(requested_seed="1",map_width="100",map_height="60",seasonal_observation_version="1",food_store_count="1")
            segments=[(0,autumn,a),(autumn,winter,b)]
            def receipt(f,v):(f/f"{prefix}.seasonal-observations.csv").write_text(",".join(FIELDS)+"\n"+v)
            def snapshots(f,v):(f/f"{prefix}.food-stocks.csv").write_text("tick,store_index,building_local_id,tile,"+",".join(BOOK)+"\n"+v)
            autumn_row=f"{autumn},3,1,2,0,0,8,2,5,50,0\n"
            winter_row=f"{winter},3,1,2,0,0,8,3,5,10,0\n"
            receipt(a,autumn_row);receipt(b,winter_row)
            snapshots(a,f"0,0,0,0,0,0,0,0,0,0,0,0\n{autumn},0,2,8,0,0,0,0,{autumn},50,0,0\n")
            snapshots(b,f"{autumn},0,2,8,0,0,0,0,{autumn},50,0,0\n{winter},0,2,8,0,0,0,0,{autumn},50,{winter},10\n")
            self.assertEqual(audit(segments,info),dict(paid_observations=2,levels={"5":2}))
            self.assertEqual(list(paid_rows(b,prefix,100,60)),[(winter,3,19)])
            for bad in (winter_row.replace(",8,3,5,",",8,2,5,"),winter_row.replace(",10,0",",10,1"),winter_row.replace(",2,0,0,",",3,0,0,")):
                receipt(b,bad)
                with self.assertRaises(ValueError):audit(segments,info)
            receipt(b,winter_row)
            snapshots(b,f"{autumn},0,2,8,0,0,0,0,{autumn},50,0,0\n{winter},0,2,8,0,0,0,0,{autumn},50,{winter},11\n")
            with self.assertRaises(ValueError):audit(segments,info)
if __name__=="__main__":
    unittest.main()
