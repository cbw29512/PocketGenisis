"""Verify actual writer observations from controlled distinct calendar seasons."""
import sys
from pathlib import Path
from audit_seasonal_observation import audit,paid_rows,YEAR
root=Path(sys.argv[1])
autumn=20*YEAR+2*(YEAR//4);winter=20*YEAR+3*(YEAR//4)
segments=[(autumn-1,autumn,root/"a"),(autumn,winter,root/"b")]
info=dict(requested_seed="47",map_width="100",map_height="60",seasonal_observation_version="1",food_store_count="4")
if [r for a,b,f in segments for r in paid_rows(f,"seed-47",100,60)]!=[(autumn,3,19),(winter,3,19)]:
    raise RuntimeError("Actual paid seasonal observation receipts missing")
if audit(segments,info)!={"paid_observations":2,"levels":{"5":2}}:
    raise RuntimeError("Seasonal memory does not reconcile")
print("PASS actual C++ paid seasonal receipts, elapsed calendar and persisted store book")
