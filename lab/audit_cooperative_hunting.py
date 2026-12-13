"""Real paired food production: match paid labor, material use and animal removal."""
from collections import Counter
from heapq import merge
from itertools import groupby
from observatory_evidence import rows,uint
U64=(1<<64)-1
FIELDS=("tick","actor_id","helper_id","community_id","helper_community_id","tile","retained_level",
    "helper_level","species","animals_before","animals_after","meat_before","meat_after",
    "tool_before","tool_after","stone_before","stone_after","kind")
YIELD=(6,2,5,8,2)
DURABILITY=8

def receipts(folder,prefix):
    prior=0;seen=set();tiles=set()
    for r in rows(folder/f"{prefix}.cooperative-hunting.csv",FIELDS):
        v=tuple(uint(r[k],k,U64) for k in FIELDS)
        tick,actor,helper,community,helper_community,tile,level,helper_level,species,old,new,meat,output,tool,after,stone,remaining,kind=v
        if (not tick or tick<prior or actor<3 or not community or tile>=6000 or not 1<=level<=5 or
                kind not in (0,1) or max(stone,remaining)>65535 or max(old,new)>64):
            raise ValueError("Invalid cooperative hunting identity")
        if tick!=prior:
            seen.clear();tiles.clear();prior=tick
        if actor in seen or (helper and helper in seen) or tile in tiles:
            raise ValueError("Repeated cooperative labor or physical site")
        if kind==0:
            if (helper or helper_community or helper_level or species!=7 or old or new or meat or output or
                    tool or after!=DURABILITY or not stone or remaining!=stone-1):
                raise ValueError("Preparation is not a paid harvest")
        elif (helper<3 or helper==actor or not helper_community or not 1<=helper_level<=5 or species>=5 or
                not old or new!=old-1 or meat or output!=YIELD[species] or not 1<=tool<=DURABILITY or
                after!=tool-1 or stone!=remaining):
            raise ValueError("Physical animal output or paired tool wear mismatch")
        seen.add(actor)
        if helper:seen.add(helper)
        tiles.add(tile)
        yield v

def paid_rows(folder,prefix):
    for v in receipts(folder,prefix):
        yield v[0],v[1],18
        if v[2]:yield v[0],v[2],18

def tool_rows(folder,prefix):
    for r in receipts(folder,prefix):
        yield r[0],r[1],r[5],"use" if r[-1] else "craft",r[13],r[14],r[3]

def audit(segments,info):
    if info.get("cooperative_hunting_version")!="1":
        raise ValueError("Unsupported cooperative hunting policy")
    prefix=f"seed-{info['requested_seed']}"
    prep=pairs=paid=0
    last=0
    for start,end,folder in segments:
        if start!=last:raise ValueError("Discontinuous cooperative harvest evidence")
        def paid_hunts():
            for v in receipts(folder,prefix):
                yield v[0],0,v
        def animal_rows():
            for r in rows(folder/f"{prefix}.animal-harvests.csv",("tick","actor_id","tile","species","source",
                        "animals_before","animals_after","meat_added")):
                if r["source"]=="wild":
                    t,a,i,k,b,n,m=(uint(r[x],x,U64) for x in ("tick","actor_id","tile","species",
                        "animals_before","animals_after","meat_added"))
                    yield t+1,1,(a,i,k,b,n,m)
        for tick,group in groupby(merge(paid_hunts(),animal_rows(),key=lambda r:(r[0],r[1])),key=lambda r:r[0]):
            expected=Counter();actual=Counter()
            for _,kind,r in group:
                if kind==0:
                    if not start<tick<=end:raise ValueError("Paid hunt outside published segment")
                    if r[-1]:
                        pairs+=1;paid+=2
                        expected[(r[1],r[5],r[8],r[9],r[10],r[12])]+=1
                    else:prep+=1;paid+=1
                else:actual[r]+=1
            if any(actual[k]<n for k,n in expected.items()):
                raise ValueError("Cooperative harvest lacks actual animal removal receipt")
        last=end
    return {"prepared":prep,"harvests":pairs,"paid_actions":paid}
