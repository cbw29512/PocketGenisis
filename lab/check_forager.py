"""Read actual finite food delivery, conserved portable custody, and paid work."""
import sys
from pathlib import Path
from audit_portable_delivery import paid_rows, audit, receipts
from audit_career_time import audit as career
from observatory_segment_prefix import committed_prefix
root=Path(sys.argv[1]);engine=root/"engine"
info,segments=committed_prefix(engine,2,verify_all=True)
width,height=int(info["map_width"]),int(info["map_height"])
actual=list(receipts(root,"seed-47",width,height))
if len(actual)!=1 or actual[0][1:]!=(3,4,1,5):
    raise RuntimeError("Actual paid Forager receipt missing")
recorded=[row for a,b,folder in segments for row in paid_rows(folder,"seed-47",width,height)]
expected=[(1,3,16),(2,3,16)]
if recorded!=expected or career(engine,2)["paid_ticks"]["16"]!=2:
    raise RuntimeError("Actual Forager work missing across checkpoint restart")
if audit(segments,info)!={"paid_deliveries":2,"levels":{"5":2}}:
    raise RuntimeError("Actual portable food debit and custody do not reconcile")
print("PASS actual full engine food delivery, career credit, restart and portable inventory replay")
