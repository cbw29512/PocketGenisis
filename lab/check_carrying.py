"""Independent actual C++ basket custody, supply and paid receipt check."""
from pathlib import Path
import sys
from audit_carrying import audit, paid_rows
from observatory_segment_prefix import committed_prefix
from audit_career_time import audit as career
from audit_economic_work import audit as economy
folder=Path(sys.argv[1])
info=dict(carrying_version="1",requested_seed="47")
assert audit([(0,4,folder)],info)=={"paid_actions":3,"made":1,"deliveries":1,"levels":{"5":3}}
assert list(paid_rows(folder,"seed-47"))==[(2,3,21),(3,3,21),(4,3,21)]
engine=folder/"engine"
info,segments=committed_prefix(engine,5,verify_all=True)
assert audit(segments,info)=={"paid_actions":2,"made":1,"deliveries":1,"levels":{"5":2}}
assert career(engine,5)["paid_ticks"]["21"]==2
assert economy(engine,5)["checkpoint_tick"]==5
print("PASS actual full-engine carrier assembly, delivery, restart and independent stock/career audits")
