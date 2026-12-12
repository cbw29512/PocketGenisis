"""Reconcile actual extracted ore, paid career and persisted physical states."""
import sys
from pathlib import Path
from observatory_segment_prefix import committed_prefix
from audit_prospecting import audit
from audit_career_time import audit as career_audit

def main(root):
    info,segments=committed_prefix(root,20)
    result=audit(segments,info)
    assert result["paid_surveys"]==3 and result["paid_mining_actions"]>=11 and result["extracted_ore_units"]>0
    assert career_audit(root,20)["checkpoint_tick"]==20
    path=root/"segments/9-20.segment/seed-47.prospecting.csv"
    prior=path.read_text()
    lines=prior.splitlines()
    index=next(i for i,line in enumerate(lines[1:],1) if line.split(",")[6]=="7")
    fields=lines[index].split(",")
    fields[8]=fields[7]  # false conservation: ore stays inside the deposit.
    lines[index]=",".join(fields)
    path.write_text("\n".join(lines)+"\n")
    try:
        try:audit(segments,info)
        except ValueError:pass
        else:raise AssertionError("Forged extraction accepted")
    finally:path.write_text(prior)
    print("PASS actual paid mining, physical geological replay and corruption refusal")

if __name__=="__main__":main(Path(sys.argv[1]))
