import tempfile
import unittest
from pathlib import Path
from audit_pollution import PollutionReplay
from audit_water_finder import paid_rows

class WaterFinderReplayTest(unittest.TestCase):
    def test_paid_recipient_custody_survives_segment_then_drinks_at_original_source(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            a, b = root / "a", root / "b"
            a.mkdir(); b.mkdir()
            prefix = "seed-1"
            headers = {
                "pollution": "tick,sequence,event,tile,burden_before,burden_after,actor_id,water_before,water_after,provider_id,exposure_selected,water_finder_level",
                "water-treatment": "tick,recipient_id,level",
                "disease-rolls": "tick,roll_kind,pixel_id,water_tile,organic_burden,water_before,water_after,water_source_tick,prevention_faces",
                "services": "tick,manure_lost,pollution_recovered,pollution_burden,polluted_tiles,portable_gathered_water,portable_consumed_water,portable_water",
                "pixels": "tick,event,pixel_id,carried_water,carried_water_source_plus_one,carried_water_source_burden,pending_water_tick,pending_water_burden,pending_water_tile_plus_one,pending_water_before,pending_water_prevention",
            }
            def write(folder, name, body):
                (folder / f"{prefix}.{name}.csv").write_text(headers[name]+"\n"+body)
            source = "1,0,1,8,0,5,0,0,0,0,0,0\n2,0,4,8,5,5,4,20,19,3,0,2\n"
            write(a, "pollution", source)
            write(a, "water-treatment", "")
            write(a, "disease-rolls", "")
            write(a, "services", "0,0,0,0,0,0,0,0\n30,5,0,5,1,1,0,1\n")
            held = "30,sample,4,1,9,5,0,0,0,0,0\n"
            write(a, "pixels", "0,sample,4,0,0,0,0,0,0,0,0\n"+held)
            write(b, "pollution", "31,0,5,8,5,5,4,1,0,4,1,0\n")
            write(b, "water-treatment", "")
            write(b, "disease-rolls", "60,pollution_exposure,4,8,5,1,0,31,0\n")
            write(b, "services", "30,5,0,5,1,1,0,1\n60,5,0,5,1,1,1,0\n")
            write(b, "pixels", held+"60,sample,4,0,0,0,0,0,0,0,0\n")
            replay = PollutionReplay(6000, "4", 100)
            replay.segment(a, prefix, 0, 30)
            self.assertEqual(replay.carried, {4: (8, 5)})
            replay.segment(b, prefix, 30, 60)
            self.assertEqual((replay.gathered, replay.consumed, replay.draws), (1, 1, 1))
            self.assertEqual(list(paid_rows(a, prefix)), [(2, 3, 14)])
            for altered in (source.replace("20,19,3,0,2", "12,11,3,0,2"),
                            source.replace("20,19,3,0,2", "20,20,3,0,2"),
                            source.replace("20,19,3,0,2", "20,19,4,0,2"),
                            source.replace("20,19,3,0,2", "20,19,3,0,6")):
                write(a, "pollution", altered)
                with self.assertRaises(ValueError):
                    list(paid_rows(a, prefix))
                with self.assertRaises(ValueError):
                    PollutionReplay(6000, "4").segment(a, prefix, 0, 30)
            # An unqualified third-party collector is not an ordinary gathering action.
            write(a, "pollution", source.replace("20,19,3,0,2", "20,19,3,0,0"))
            with self.assertRaises(ValueError):
                PollutionReplay(6000, "4").segment(a, prefix, 0, 30)

if __name__ == "__main__":
    unittest.main()
