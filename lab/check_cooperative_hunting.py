"""Check actual paid preparation, paired harvest, distinct meat, and restart."""
import sys
from pathlib import Path
from audit_cooperative_hunting import audit, paid_rows
from audit_career_time import audit as careers
from audit_economic_work import audit as economy
from audit_material_tools import MaterialTools
from audit_material_work import harvests
from observatory_segment_prefix import committed_prefix
root=Path(sys.argv[1]);info,segments=committed_prefix(root,2,verify_all=True)
prefix="seed-47"
if [r for a,b,f in segments for r in paid_rows(f,prefix)]!=[(1,3,18),(2,3,18),(2,4,18)]:
    raise RuntimeError("Actual two independent labor allocations missing")
if audit(segments,info)!={"prepared":1,"harvests":1,"paid_actions":3} or careers(root,2)["paid_ticks"]["18"]!=3:
    raise RuntimeError("Actual paired hunt and prep work do not reconcile")
tools=MaterialTools(info["clothing_work_version"])
for start,end,folder in segments:
    tools.segment(folder,prefix,start,end,info["equipment_production_evidence_version"],True)
    list(harvests(folder,prefix,start,end))
if economy(root,2)["checkpoint_tick"]!=2 or tools.crafted!=1 or tools.used!=1 or sum(tools.stock.values())!=7:
    raise RuntimeError("Physical implement custody does not reconcile")
print("PASS actual paired hunt, real animal receipt, role credit, material ledger and restart")
