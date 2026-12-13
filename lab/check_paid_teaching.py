"""Validate the actual C++ teacher receipts and announcements across a save."""
import sys
from pathlib import Path
from audit_teaching_work import audit
from observatory_teaching import teaching_stream
from observatory_retired_history import retired_records, HEADER
from observatory_live_checkpoint import fnv1a

root = Path(sys.argv[1])
split, end = map(int, (root / "bounds.txt").read_text().split())
segments = [(0, split, root / "a"), (split, end, root / "b")]
report = audit(segments, dict(requested_seed="47", teaching_work_version="1"))
if report != dict(paid_lessons=2, levels={"1": 2}, saved_interval_ticks=1, fractional_credit=2000):
    raise RuntimeError("Actual C++ teaching work did not reconcile")
events = [r for start, end, folder in segments
          for r in teaching_stream(folder, "seed-47", start, end, "3", 0, end)]
if len(events) != 2:
    raise RuntimeError("Actual teacher history announcements did not reconcile")
blob = (root / "checkpoint/lab-history-0.pglh").read_bytes()
causes = ["0"]*11
causes[1] = "1"  # dehydration code 2
checkpoint = dict(external_deaths=1, profile_identity=123, accepted_seed=47,
                  next_pixel_id=6, tick=end+1, external_history_fingerprint=str(fnv1a(blob[HEADER.size:-4])),
                  external_death_causes=causes)
retired = list(retired_records(root, checkpoint))
if retired != [(3, end+1, 2, None, None)]:
    raise RuntimeError("New teacher archive reader mismatch")
print("PASS actual two-segment paid teacher writer, independent time/carry and Pixel history replay")
