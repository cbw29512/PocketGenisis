"""Reconcile actual extracted ore, paid career and persisted physical states."""
import sys
from pathlib import Path
from observatory_segment_prefix import committed_prefix
from audit_prospecting import audit
from audit_career_time import audit as career_audit

def main(root,haul=False):
    terminal=65 if haul else 20
    info,segments=committed_prefix(root,terminal)
    result=audit(segments,info)
    assert result["paid_surveys"]>=3 and result["paid_mining_actions"]>=11 and result["extracted_ore_units"]>0
    assert career_audit(root,terminal)["checkpoint_tick"]==terminal
    if haul:
        assert result["stockpile_work"]==7 and result["manually_transferred_ore"]>0
        folder=next(folder for _,_,folder in segments if any(l.split(",")[6]=="11" for l in (folder/"seed-47.prospecting.csv").read_text().splitlines()[1:]))
        file=folder/"seed-47.prospecting.csv"
        original=file.read_text()
        for col in (21,23):
            lines=original.splitlines()
            idx=next(i for i,l in enumerate(lines[1:],1) if l.split(",")[6]=="11")
            fields=lines[idx].split(",");fields[col]=str(int(fields[col])+1);lines[idx]=",".join(fields)
            file.write_text("\n".join(lines)+"\n")
            try:
                try:audit(segments,info)
                except ValueError:pass
                else:raise AssertionError("Forged physical ore transfer accepted")
            finally:file.write_text(original)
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

if __name__=="__main__":main(Path(sys.argv[1]),len(sys.argv)>2 and sys.argv[2]=="haul")
