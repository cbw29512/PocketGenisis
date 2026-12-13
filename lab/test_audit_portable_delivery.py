import tempfile
import unittest
from pathlib import Path
from audit_portable_delivery import audit, paid_rows, FIELDS

class PortableDeliveryReplayTest(unittest.TestCase):
    def test_conserved_delivery_and_external_death_custody(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);a=root/"a";b=root/"b";a.mkdir();b.mkdir()
            prefix="seed-1"
            info=dict(requested_seed="1",map_width="100",map_height="60",portable_food_delivery_version="1")
            segments=[(0,30,a),(30,60,b)]
            def receipt(folder, body):
                (folder/f"{prefix}.portable-food-deliveries.csv").write_text(",".join(FIELDS)+"\n"+body)
            def service(folder, body):
                (folder/f"{prefix}.services.csv").write_text(
                    "tick,portable_gathered_food,portable_consumed_food,portable_spoiled_food,"
                    "portable_food,portable_dead_food,portable_external_dead_food\n"+body)
            first="2,3,4,1,241,1,8,9,2,20,19\n"
            second="31,3,5,1,270,3,8,9,5,19,18\n"
            receipt(a,first);receipt(b,second)
            service(a,"0,0,0,0,0,0,0\n30,1,0,0,0,1,0\n")
            service(b,"30,1,0,0,0,0,1\n60,3,1,0,1,0,1\n")
            self.assertEqual(audit(segments,info),{"paid_deliveries":2,"levels":{"2":1,"5":1}})
            self.assertEqual(list(paid_rows(a,prefix,100,60)),[(2,3,16)])
            for altered in (second.replace(",270,3,",",270,4,"),
                            second.replace(",270,3,",",270,1,"),
                            second.replace(",8,9,5,",",8,10,5,"),
                            second.replace(",270,3,",",271,3,"),
                            second.replace(",19,18",",19,17")):
                receipt(b,altered)
                with self.assertRaises(ValueError):
                    audit(segments,info)
            receipt(b,second)
            service(b,"30,1,0,0,0,0,0\n60,3,1,0,1,0,1\n")
            with self.assertRaises(ValueError):
                audit(segments,info)
if __name__=="__main__":
    unittest.main()
