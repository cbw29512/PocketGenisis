"""Check the real C++ paid treatment writer across a restart."""
import sys
from pathlib import Path
from audit_recovery import audit

root = Path(sys.argv[1])
split, end = map(int, (root / "bounds.txt").read_text().split())
result = audit([(0, split, root / "a"), (split, end, root / "b")],
               {"accepted_seed": "47", "active_capacity": "4096",
                "recovery_runtime_version": "4"}, "seed-47")
if any(result.get(k) != v for k, v in
       {"admitted": 1, "failed": 1, "treated": 1, "recovered": 1,
        "active_episodes": 0, "paid_level_counts": {"5": 1}}.items()):
    raise RuntimeError("Actual recovery writer does not reconcile")
print("PASS independent actual wound writer D1000 and paid level replay")
