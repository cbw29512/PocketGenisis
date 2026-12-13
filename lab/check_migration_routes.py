"""Check actual C++ paid route guidance and restart evidence."""
from pathlib import Path
import sys
from audit_migration_routes import audit,paid_rows
from audit_career_time import audit as career
from observatory_segment_prefix import committed_prefix
root=Path(sys.argv[1])
info=dict(requested_seed="47",map_width="100",map_height="60",migration_routes_version="1")
assert list(paid_rows(root,"seed-47",100,60))==[(864001,3,20)]
engine=root/"engine"
info,segments=committed_prefix(engine,2,verify_all=True)
assert audit(segments,info)=={"paid_guidance":1,"levels":{"5":1}}
assert career(engine,2)["paid_ticks"]["20"]==1
print("PASS actual paid route guidance and full-engine checkpoint reconciliation")
