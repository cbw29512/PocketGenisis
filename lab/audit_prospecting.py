"""Replay real paid prospecting without inferring hidden knowledge or ore output."""
import csv
from collections import defaultdict
from observatory_evidence import rows, uint

FIELDS=("tick","actor_id","tile","before","after","kind")
TILES=6000


def receipts(folder,prefix):
    for row in rows(folder/f"{prefix}.prospecting.csv",FIELDS):
        tick,actor,tile,before,after,kind=(uint(row[k],k) for k in FIELDS)
        if not tick or actor<3 or tile>=TILES or not 0<=before<3 or after!=before+1 or kind>13 or (after<3 and kind):
            raise ValueError("Invalid paid survey row")
        yield tick,actor,tile,before,after,kind


def paid_rows(folder,prefix):
    for tick,actor,*_ in receipts(folder,prefix): yield tick,actor,11


def land(folder,prefix):
    result={}
    with (folder/f"{prefix}.land.csv").open(newline="") as f:
        for row in csv.DictReader(f,strict=True):
            x,y,kind,remaining,surface=(uint(row[k],k) for k in ("x","y","mineral","ore_units","surface"))
            tile=y*100+x
            if x>=100 or y>=60 or tile in result or kind>13 or surface>3 or (not kind and remaining):
                raise ValueError("Invalid source endowment map")
            result[tile]=(kind,remaining,surface)
    if len(result)!=TILES:raise ValueError("Incomplete source endowment map")
    return result


def frames(folder,prefix):
    result={}
    for row in rows(folder/f"{prefix}.prospecting-state.csv",("tick","tile","progress","discovered","kind","remaining")):
        tick,tile,progress,discovered,kind,remaining=(uint(row[k],k) for k in ("tick","tile","progress","discovered","kind","remaining"))
        if tile==TILES:
            if tick in result or any((progress,discovered,kind,remaining)):raise ValueError("Invalid survey frame sentinel")
            result[tick]={};continue
        if (tick not in result or tile>=TILES or tile in result[tick] or not 1<=progress<=3 or
                discovered not in (0,1) or kind>13 or bool(discovered)!=(progress==3 and kind!=0) or
                (not discovered and (kind or remaining))):raise ValueError("Invalid survey frame row")
        result[tick][tile]=(progress,discovered,kind,remaining)
    return result


def audit(segments,info):
    if info.get("prospecting_evidence_version")!="1":raise ValueError("Unsupported prospecting policy")
    prefix=f"seed-{info['requested_seed']}";prior={};origin=None;actions=completed=0
    for start,end,folder in segments:
        current=land(folder,prefix)
        # No extraction owner enabled: every finite stock and kind remains
        # identical to the actual accepted planet, not regenerated on access.
        if origin is None:origin=current
        elif current!=origin:raise ValueError("Natural mineral stock changed without extraction")
        snapshots=frames(folder,prefix)
        if set(snapshots)!={start,end} or snapshots[start]!=prior:raise ValueError("Survey checkpoint boundary mismatch")
        state=prior.copy();previous_tick=start;seen=set()
        for tick,actor,tile,before,after,kind in receipts(folder,prefix):
            if not start<tick<=end:raise ValueError("Survey outside committed segment")
            if tick!=previous_tick:seen=set();previous_tick=tick
            if tile in seen:raise ValueError("Multiple paid surveys on one tile in a tick")
            seen.add(tile)
            real,remaining,surface=current[tile]
            if surface!=0 or state.get(tile,(0,0,0,0))[0]!=before or (after==3 and kind!=(real if 1<=real<=8 else 0)):
                raise ValueError("Survey concealed/revealed state does not match actual deposit")
            reveal=after==3 and 1<=real<=8
            state[tile]=(after,int(reveal),real if reveal else 0,remaining if reveal else 0)
            actions+=1;completed+=after==3
        if snapshots[end]!=state:raise ValueError("Survey records do not reconcile to actual terminal state")
        prior=state
    return dict(paid_surveys=actions,completed_tiles=completed,partly_surveyed=sum(v[0]<3 for v in prior.values()))
