import tempfile
import unittest
from pathlib import Path
from audit_pollution import PollutionReplay
from audit_waste_handler import paid_rows

class WasteHandlerReplayTest(unittest.TestCase):
    def test_conserved_disposal_and_forged_transfer_rejections(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            prefix = "seed-1"
            headers = {
                "pollution": "tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after,provider_id,exposure_selected,water_finder_level,destination_plus_one,waste_handler_level,destination_before,destination_after",
                "water-treatment": "tick,recipient_id,level",
                "disease-rolls": "tick,roll_kind,pixel_id,water_tile,organic_burden,water_before,water_after,water_source_tick,prevention_faces",
                "services": "tick,manure_lost,pollution_recovered,pollution_burden,polluted_tiles,portable_gathered_water,portable_consumed_water,portable_water",
                "pixels": "tick,event,pixel_id,carried_water,carried_water_source_plus_one,carried_water_source_burden,pending_water_tick,pending_water_burden,pending_water_tile_plus_one,pending_water_before,pending_water_prevention",
            }
            def write(name, body):
                (root / f"{prefix}.{name}.csv").write_text(headers[name]+"\n"+body)
            # Source and destination are adjacent on the actual map; total
            # waste is conserved, not counted twice as deposit or recovery.
            source = "1,0,1,8,0,5,0,0,0,0,0,0,0,0,0,0\n2,0,6,8,5,4,3,0,0,0,0,0,10,5,0,1\n"
            write("pollution", source)
            write("water-treatment", "")
            write("disease-rolls", "")
            write("services", "0,0,0,0,0,0,0,0\n30,5,0,5,2,0,0,0\n")
            write("pixels", "0,sample,3,0,0,0,0,0,0,0,0\n30,sample,3,0,0,0,0,0,0,0,0\n")
            replay = PollutionReplay(6000, "5", 100, 100)
            replay.segment(root, prefix, 0, 30)
            self.assertEqual((replay.deposited, replay.recovered, replay.burden), (5, 0, {8: 4, 9: 1}))
            self.assertEqual(list(paid_rows(root,prefix)), [(2,3,15)])
            for bad in (source.replace("10,5,0,1","10,5,0,2"),
                        source.replace("10,5,0,1","10,5,1,2"),
                        source.replace("10,5,0,1","12,5,0,1"),
                        source.replace("10,5,0,1","10,0,0,1"),
                        source.replace("8,5,4,3","8,5,3,3")):
                write("pollution",bad)
                with self.assertRaises(ValueError):
                    PollutionReplay(6000, "5", 100, 100).segment(root, prefix, 0, 30)
            write("pollution",source.replace("10,5,0,1","10,5,0,2"))
            with self.assertRaises(ValueError):
                list(paid_rows(root,prefix))
if __name__=="__main__":
    unittest.main()
