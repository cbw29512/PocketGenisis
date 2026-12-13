import tempfile
import unittest
from pathlib import Path
from audit_animal_tracking import audit, paid_rows, FIELDS, MEMORY

class AnimalTrackingReplayTest(unittest.TestCase):
    def test_real_track_provenance_and_expiry(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);a=root/"a";b=root/"b";a.mkdir();b.mkdir()
            prefix="seed-1";segments=[(0,30,a),(30,130,b)]
            info=dict(requested_seed="1",map_width="100",map_height="60",animal_tracking_version="1")
            def receipt(folder, body):
                (folder/f"{prefix}.animal-tracking.csv").write_text(",".join(FIELDS)+"\n"+body)
            def people(folder,body):
                (folder/f"{prefix}.pixels.csv").write_text("tick,event,pixel_id,"+",".join(MEMORY)+"\n"+body)
            initial="2,3,4,1,0,107,8,9,5,0,2,0\n"
            receipt(a,initial);receipt(b,"")
            people(a,"0,sample,4,0,0\n30,sample,4,9,107\n")
            people(b,"30,sample,4,9,107\n130,sample,4,0,0\n")
            self.assertEqual(audit(segments,info),{"paid_observations":1,"levels":{"5":1}})
            self.assertEqual(list(paid_rows(a,prefix,100,60)),[(2,3,17)])
            for altered in (initial.replace(",107,",",108,"),
                            initial.replace(",8,9,5,",",8,10,5,"),
                            initial.replace(",5,0,2,0",",5,0,0,0"),
                            initial.replace(",5,0,2,0",",5,5,2,0")):
                receipt(a,altered)
                with self.assertRaises(ValueError):
                    audit(segments,info)
            receipt(a,initial)
            people(b,"30,sample,4,9,107\n130,sample,4,7,107\n")
            with self.assertRaises(ValueError):
                audit(segments,info)
if __name__=="__main__":
    unittest.main()
