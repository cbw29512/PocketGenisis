"""Verify actual C++ disease-writer receipts with the production timeline reader."""
import sys
from pathlib import Path
from observatory_disease_history import disease_stream


def main(prefix):
    life = dict(identity={"birth_tick": "1"}, death_tick=None, death_cause_code=None)
    state = dict(active={}, fatal=False)
    a = list(disease_stream(Path(prefix+"-first.disease.csv"), 0, 660, "3", 0, 960,
                            life, state, 42, "3"))
    b = list(disease_stream(Path(prefix+"-second.disease.csv"), 660, 960, "3", 0, 960,
                            life, state, 42, "3"))
    assert len(a) == len(b) == 1 and not state["active"]
    onset, outcome = a[0][3], b[0][3]
    assert onset["row"]["event"] == "transmission" and outcome["row"]["event"] == "recovery"
    assert onset["episode_ref"] == outcome["episode_ref"] == "illness:3:0:600"
    assert onset["receipt_ref"] in outcome["evidence_refs"]
    assert len(outcome["evidence_refs"]) == 3
    print("PASS actual contact and recovery writer receipts share stable episode identity across segments")


if __name__ == "__main__":
    main(sys.argv[1])
