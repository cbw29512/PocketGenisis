"""Read actual paid observation, remembered location and career evidence."""
import sys
from pathlib import Path
from audit_animal_tracking import paid_rows, audit, receipts
from audit_career_time import audit as career
from observatory_segment_prefix import committed_prefix
root=Path(sys.argv[1]);engine=root/"engine"
info,segments=committed_prefix(engine,2,verify_all=True)
width,height=int(info["map_width"]),int(info["map_height"])
standalone=list(receipts(root,"seed-47",width,height))
if len(standalone)!=1 or standalone[0][1:3]!=(3,4) or standalone[0][7]!=5:
    raise RuntimeError("Actual paid track writer evidence missing")
observed=[r for a,b,folder in segments for r in paid_rows(folder,"seed-47",width,height)]
if observed!=[(1,3,17)] or career(engine,2)["paid_ticks"]["17"]!=1:
    raise RuntimeError("Actual paid observation missing across restart")
if audit(segments,info)!={"paid_observations":1,"levels":{"5":1}}:
    raise RuntimeError("Actual tracked location memory does not reconcile")
print("PASS actual full-engine paid tracker, remembered location and checkpoint replay")
