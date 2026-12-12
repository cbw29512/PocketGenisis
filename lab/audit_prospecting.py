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


MINE_FIELDS=("operation","ore_before","ore_after","bin_before","bin_after","tool_before","tool_after",
             "wood_before","wood_after","stone_before","stone_after")
STORE_FIELDS=("store_tile","store_before","store_after","stored_before","stored_after","actor_from","actor_to")

def work_rows(folder,prefix,version):
    if version=="1":
        for tick,actor,*_ in receipts(folder,prefix):yield tick,actor,11
        return
    if version not in ("2","3"):raise ValueError("Unsupported mineral work policy")
    for row in rows(folder/f"{prefix}.prospecting.csv",FIELDS+MINE_FIELDS):
        vals=[uint(row[k],k) for k in FIELDS+MINE_FIELDS]
        tick,actor,tile,before,after,kind,op,*physical=vals
        if not tick or actor<3 or tile>=TILES or op not in ((0,3,4,5,6,7,8,9,10,11) if version=="3" else (0,3,4,5,6,7)):
            raise ValueError("Invalid paid mineral work row")
        if not op and (not 0<=before<3 or after!=before+1 or kind>8 or (after<3 and kind) or any(physical)):
            raise ValueError("Invalid survey result")
        yield tick,actor,11 if not op else 12

def paid_rows(folder,prefix,version="1"):
    yield from work_rows(folder,prefix,version)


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
    if info.get("prospecting_evidence_version") in ("2","3"):return audit_mines(segments,info)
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


def adjacent(a,b):
    return 0<=a<TILES and 0<=b<TILES and abs(a%100-b%100)+abs(a//100-b//100)==1

def mine_frames(folder,prefix,stores=False):
    result={}
    keys=("tick","tile","progress","discovered","kind","remaining","mine_progress","ore_bin","mine_tool")
    if stores:keys+=("store_tile","store_progress","stored_ore")
    for row in rows(folder/f"{prefix}.prospecting-state.csv",keys):
        tick,tile,*v=(uint(row[k],k) for k in keys)
        if tile==TILES:
            if tick in result or any(v):raise ValueError("Invalid mineral frame sentinel")
            result[tick]={};continue
        progress,discovered,kind,remaining,build,stock,tool=v[:7]
        store,stage,stored=v[7:] if stores else (0,0,0)
        if (tick not in result or tile>=TILES or tile in result[tick] or not 1<=progress<=3 or
            discovered not in (0,1) or kind>8 or bool(discovered)!=(progress==3 and 1<=kind<=8) or
            (not discovered and any((kind,remaining,build,stock,tool))) or build>9 or stock>32 or tool>8 or
            (build<9 and (stock or tool or stored or store)) or (stock+stored+tool)%8 or
            bool(store)!=bool(stage) or stage>7 or stored>48 or (stage<7 and stored) or
            (store and (not adjacent(tile,store-1) or not (stock+stored)))):
            raise ValueError("Invalid mineral frame")
        result[tick][tile]=tuple(v)
    if stores:
        for frame in result.values():
            destinations=[v[7]-1 for v in frame.values() if v[7]]
            if len(set(destinations))!=len(destinations) or any(frame.get(t,(0,)*10)[4] for t in destinations):
                raise ValueError("Overlapping ore stockpile")
    return result

def audit_mines(segments,info):
    prefix=f"seed-{info['requested_seed']}";prior={};previous_land=None
    surveys=completed=paid_mines=extracted=0
    stores=info.get("prospecting_evidence_version")=="3"
    fields=FIELDS+MINE_FIELDS+(STORE_FIELDS if stores else ())
    preparations=delivered=0
    richness=(0,100,55,55,80,80,20,20,10,240,200,35,60,45)
    for start,end,folder in segments:
        current=land(folder,prefix)
        snapshots=mine_frames(folder,prefix,stores)
        if set(snapshots)!={start,end} or snapshots[start]!=prior:raise ValueError("Mineral checkpoint boundary mismatch")
        state=prior.copy();prev=start;seen=set()
        work=[tuple(uint(row[k],k) for k in fields)
              for row in rows(folder/f"{prefix}.prospecting.csv",fields)]
        depletion=defaultdict(int)
        for row in work:
            if row[6]==7:depletion[row[2]]+=1
        # The land map is emitted at segment OPEN, then immutable.
        # Carry the physical closing stock forward from actual receipts.
        original=current
        if previous_land is not None and current!=previous_land:
            raise ValueError("Geological stock changed across checkpoint boundary")
        for tile,(kind,remaining,surface) in current.items():
            if remaining>richness[kind] or depletion[tile]>remaining:
                raise ValueError("Geological depletion exceeds finite endowment")
        for row in work:
            tick,actor,tile,before,after,kind,op,ore0,ore1,bin0,bin1,tool0,tool1,wood0,wood1,stone0,stone1=row[:17]
            store,stage0,stage1,stored0,stored1,from_tile,to_tile=row[17:] if stores else (0,0,0,0,0,tile,tile)
            if not start<tick<=end or tick<prev or actor<3 or tile>=TILES:raise ValueError("Mineral action outside local timeline")
            if tick!=prev:seen=set();prev=tick
            if tile in seen:raise ValueError("Multiple geological work actions at one tile/tick")
            seen.add(tile)
            real,starting,surface=original[tile]
            if surface!=0:raise ValueError("Mineral work must be on land")
            old=state.get(tile,(0,)*(10 if stores else 7))
            progress,discovered,known,remaining,build,stock,tool=old[:7]
            existing,stage,stored=old[7:] if stores else (0,0,0)
            if stores and (from_tile>=TILES or to_tile>=TILES):raise ValueError("Invalid mineral actor location")
            if op==0:
                if any(row[7:17]) or any((store,stage0,stage1,stored0,stored1)) or from_tile!=tile or to_tile!=tile or before!=progress or before>=3 or after!=before+1 or kind!=(real if after==3 and 1<=real<=8 else 0):
                    raise ValueError("Survey state not supported by source deposit")
                reveal=bool(kind)
                state[tile]=(after,int(reveal),kind,starting if reveal else 0,0,0,0)+((0,0,0) if stores else ())
                surveys+=1;completed+=after==3;continue
            if not discovered or known!=kind or not 1<=kind<=8 or (before,ore0,bin0,tool0)!=(build,remaining,stock,tool):
                raise ValueError("Mining without eligible surveyed local deposit")
            if wood0<wood1 or stone0<stone1:raise ValueError("Created construction materials")
            cost=(wood0-wood1,stone0-stone1)
            expected=(before,ore0,bin0,tool0);paid_mines+=1
            storage_expected=(existing,stage,stored)
            if stores:
                if (stage0,stored0)!=(stage,stored):raise ValueError("Stockpile opening balance mismatch")
                if op<=7:
                    if from_tile!=tile or to_tile!=tile or store!=existing:
                        raise ValueError("Invalid local mining location")
                else:
                    dest=store-1
                    if not adjacent(tile,dest) or current[dest][2]!=0 or dest in seen or (existing and existing!=store):
                        raise ValueError("Unreachable or concurrently worked ore stockpile")
                    seen.add(dest)
                    if op==8:
                        if existing or stage or stored or not stock or before!=9 or cost!=(6,2) or from_tile!=dest or to_tile!=dest:
                            raise ValueError("Invalid stockpile preparation")
                        if any(v[7]==store for v in state.values()) or state.get(dest,(0,)*10)[4]:
                            raise ValueError("Duplicated ore stockpile")
                        storage_expected=(store,1,0);preparations+=1
                    elif op in (9,10):
                        if not existing or not 1<=stage<=6 or (op==10)!=(stage==6) or cost!=(0,0) or from_tile!=dest or to_tile!=dest:
                            raise ValueError("Invalid stockpile work")
                        storage_expected=(store,stage+1,stored);preparations+=1
                    elif op==11:
                        if existing!=store or stage!=7 or not stock or stored>=48 or cost!=(0,0) or from_tile!=tile or to_tile!=dest:
                            raise ValueError("Invalid physical ore handoff")
                        expected=(before,ore0,bin0-1,tool0)
                        storage_expected=(store,stage,stored+1);delivered+=1
                    else:raise ValueError("Unknown local ore work")
            if op==3 and before==0 and ore0 and cost==(4,3):expected=(1,ore0,bin0,tool0)
            elif op==5 and 1<=before<8 and cost==(0,0):expected=(before+1,ore0,bin0,tool0)
            elif op==4 and before==8 and cost==(0,0):expected=(9,ore0,bin0,tool0)
            elif op==6 and before==9 and not tool0 and ore0 and bin0<32 and cost==(0,1):expected=(9,ore0,bin0,8)
            elif op==7 and before==9 and tool0 and ore0 and bin0<32 and cost==(0,0):
                expected=(9,ore0-1,bin0+1,tool0-1);extracted+=1
            elif not stores or op not in (8,9,10,11):raise ValueError("Invalid mine transaction")
            if (after,ore1,bin1,tool1)!=expected:raise ValueError("Mine debit/credit mismatch")
            if stores and (store,stage1,stored1)!=storage_expected:raise ValueError("Stockpile debit/credit mismatch")
            state[tile]=(3,1,kind,ore1,after,bin1,tool1)+(storage_expected if stores else ())
        if snapshots[end]!=state:raise ValueError("Mineral actions do not reconcile with checkpoint")
        closing={tile:(kind,remaining-depletion[tile],surface)
                 for tile,(kind,remaining,surface) in current.items()}
        for tile,v in state.items():
            if v[1] and closing[tile][1]!=v[3]:raise ValueError("Mineral checkpoint and physical map disagree")
        previous_land=closing;prior=state
    result=dict(paid_surveys=surveys,completed_tiles=completed,partly_surveyed=sum(v[0]<3 for v in prior.values()),
                paid_mining_actions=paid_mines,extracted_ore_units=extracted)
    if stores:result.update(stockpile_work=preparations,manually_transferred_ore=delivered)
    return result
