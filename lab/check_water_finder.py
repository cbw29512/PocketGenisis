"""Verify actual C++ paid source collection and carried-drink provenance."""
import sys
from pathlib import Path
from audit_water_finder import paid_rows, FIELDS
from observatory_evidence import rows
root = Path(sys.argv[1])
paid = list(paid_rows(root, "seed-47"))
if len(paid) != 1 or paid[0][1:] != (3, 14):
    raise RuntimeError("Actual paid career receipt missing")
records = list(rows(root / "seed-47.pollution.csv", FIELDS))
if len(records) != 3:
    raise RuntimeError("Actual pollution writer events missing")
deposit, gather, drink = records
if (deposit["event"], gather["event"], drink["event"]) != ("1", "4", "5"):
    raise RuntimeError("Actual physical collection/drink order mismatch")
if (gather["provider_id"], gather["actor_id"], gather["water_finder_level"],
        gather["water_before"], gather["water_after"], drink["provider_id"],
        drink["actor_id"], drink["water_finder_level"]) != ("3", "4", "5", "20", "19", "4", "4", "0"):
    raise RuntimeError("Paid collection did not conserve physical custody")
if len({deposit["tile"], gather["tile"], drink["tile"]}) != 1 or gather["burden_before"] != "7" or drink["burden_before"] != "7":
    raise RuntimeError("Actual carried source contamination lost")
print("PASS actual paid water finder attribution and carried contamination")

from audit_career_time import audit as career_audit
from audit_pollution import PollutionReplay
from observatory_segment_prefix import committed_prefix
engine = root / "engine"
info, segments = committed_prefix(engine, 2)
if [r for start, end, folder in segments for r in paid_rows(folder, "seed-47")] != [(1, 3, 14), (2, 3, 14)]:
    raise RuntimeError("Actual full engine paid water finder work missing across restart")
if career_audit(engine, 2)["paid_ticks"]["14"] != 2:
    raise RuntimeError("Actual paid role credit does not reconcile")
replay = PollutionReplay(int(info["map_width"])*int(info["map_height"]), info["pollution_ledger_evidence_version"], 100, int(info["map_width"]))
for start, end, folder in segments:
    replay.segment(folder, "seed-47", start, end)
if replay.consumed != 2:
    raise RuntimeError("Actual two-segment water custody or use mismatch")
print("PASS actual full-engine checkpoint restart, two paid deliveries and custody replay")
