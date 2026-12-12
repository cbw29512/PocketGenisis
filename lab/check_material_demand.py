"""Verify actual unified paid material/ore work and the rooted biomass debit."""
import csv
import sys
from pathlib import Path
from observatory_segment_prefix import committed_prefix
from audit_career_time import audit as career_audit
from audit_prospecting import audit as survey_audit
from audit_material_handoffs import MaterialLocations
from audit_spectrum_environment import segment as environment_audit

def main(root):
    info, segments=committed_prefix(root,5)
    assert info["material_demand_version"]=="1"
    assert survey_audit(segments,info)["paid_surveys"]==3
    assert career_audit(root,5)["checkpoint_tick"]==5
    def replay():
        ledger=MaterialLocations("2",True)
        for start,end,folder in segments:
            ledger.segment(folder,"seed-47",start,end,info["equipment_production_evidence_version"])
        return ledger
    assert sum(h+b for h,b in replay().stock.values())==2
    counts={"material-work":0,"cordage-work":0}
    for start,end,folder in segments:
        assert environment_audit(folder,"seed-47",start,end,{}, {}, 0,100,60,{})==(0,0)
        for name in counts:
            with (folder/f"seed-47.{name}.csv").open(newline="") as stream:
                counts[name]+=sum(1 for row in csv.DictReader(stream) if int(row["actor_id"])==3)
        with (folder/"seed-47.forage.csv").open(newline="") as stream:
            snapshots=list(csv.DictReader(stream))
        with (folder/"seed-47.cordage.csv").open(newline="") as stream:
            cordage={int(r["tick"]):int(r["produced_total"]) for r in csv.DictReader(stream)}
        assert {int(r["tick"]) for r in snapshots}==set(cordage)
        for row in snapshots:
            tick,initial,stock,grown,eaten,cleared,binding=map(int,(row[k] for k in ("tick","initial","stock","grown","eaten","cleared","cordage")))
            assert initial+grown==stock+eaten+cleared+binding
            assert binding==cordage[tick]
    assert counts=={"material-work":1,"cordage-work":1}
    # A plausible-looking shortage is insufficient: replay actual local
    # stock and reject a supplied amount that was never physically present.
    folder=next(folder for _,_,folder in segments if len((folder/"seed-47.cordage-work.csv").read_text().splitlines())>1)
    source=folder/"seed-47.cordage-work.csv"; original=source.read_text()
    lines=original.splitlines();values=lines[1].split(",");values[-2:]=["2","1"]
    lines[1]=",".join(values);source.write_text("\n".join(lines)+"\n")
    try:
        try:replay()
        except ValueError:pass
        else:raise AssertionError("Forged neighborhood supply accepted")
    finally:source.write_text(original)
    forage=folder/"seed-47.forage.csv"; original=forage.read_text()
    lines=original.splitlines();values=lines[-1].split(",")
    # Falsify the binding debit while preserving the arithmetic identity.
    values[2]=str(int(values[2])+1);values[-1]=str(int(values[-1])-1);lines[-1]=",".join(values)
    forage.write_text("\n".join(lines)+"\n")
    try:
        try:
            start,end,_=next(s for s in segments if s[2]==folder)
            environment_audit(folder,"seed-47",start,end,{}, {}, 0,100,60,{})
        except ValueError:pass
        else:raise AssertionError("Unsupported rooted biomass conversion accepted")
    finally:forage.write_text(original)
    print("PASS actual paid input demand, career credits, local stock replay and conserved biomass")

if __name__=="__main__": main(Path(sys.argv[1]))
