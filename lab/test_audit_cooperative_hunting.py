import tempfile
import unittest
from pathlib import Path
from audit_cooperative_hunting import audit, paid_rows, tool_rows, FIELDS
from audit_material_tools import MaterialTools

class CooperativeHuntingReplayTest(unittest.TestCase):
    def test_actual_prep_harvest_and_material_continuity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);a=root/"a";b=root/"b";a.mkdir();b.mkdir();prefix="seed-1"
            def write(folder,name,header,body):
                (folder/f"{prefix}.{name}.csv").write_text(header+"\n"+body)
            prep="1,3,0,1,0,8,5,0,7,0,0,0,0,0,8,1,0,0\n"
            harvest="2,3,4,1,1,8,5,2,0,2,1,0,6,8,7,0,0,1\n"
            for f,data in ((a,prep),(b,harvest)):
                write(f,"cooperative-hunting",",".join(FIELDS),data)
                write(f,"material-tools","tick,actor_id,community_id,tile,kind,stone_before,stone_after,tool_before,tool_after","")
                write(f,"clothing-work","tick,actor_id,tile,community_id","")
            write(a,"animal-harvests","tick,actor_id,tile,species,source,animals_before,animals_after,meat_added","")
            write(b,"animal-harvests","tick,actor_id,tile,species,source,animals_before,animals_after,meat_added","1,3,8,0,wild,2,1,6\n")
            header="tick,kind,tile,remaining,crafted,used,repairs,restored"
            write(a,"material-tool-stocks",header,"0,boundary,0,0,0,0,0,0\n1,boundary,0,0,1,0,0,0\n1,stock,8,8,0,0,0,0\n")
            write(b,"material-tool-stocks",header,"1,boundary,0,0,1,0,0,0\n1,stock,8,8,0,0,0,0\n2,boundary,0,0,1,1,0,0\n2,stock,8,7,0,0,0,0\n")
            segments=[(0,1,a),(1,2,b)];info=dict(requested_seed="1",cooperative_hunting_version="1")
            self.assertEqual(audit(segments,info),dict(prepared=1,harvests=1,paid_actions=3))
            self.assertEqual(list(paid_rows(b,prefix)),[(2,3,18),(2,4,18)])
            self.assertEqual(list(tool_rows(a,prefix)),[(1,3,8,"craft",0,8,1)])
            ledger=MaterialTools("4")
            for start,end,f in segments:ledger.segment(f,prefix,start,end,hunting=True)
            self.assertEqual((ledger.crafted,ledger.used,ledger.stock),(1,1,{8:7}))
            for modified in (harvest.replace("2,3,4,","2,3,3,"),
                             harvest.replace(",0,6,8,7,",",0,7,8,7,"),
                             harvest.replace(",0,6,8,7,",",0,6,8,8,")):
                write(b,"cooperative-hunting",",".join(FIELDS),modified)
                with self.assertRaises(ValueError):audit(segments,info)
            write(b,"cooperative-hunting",",".join(FIELDS),harvest)
            write(b,"animal-harvests","tick,actor_id,tile,species,source,animals_before,animals_after,meat_added","")
            with self.assertRaises(ValueError):audit(segments,info)
if __name__=="__main__":
    unittest.main()
