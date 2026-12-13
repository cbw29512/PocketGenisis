"""Independent paid basket assembly, conserved moving asset and real food credit."""
from collections import Counter
from heapq import merge
from itertools import groupby
from observatory_evidence import rows,uint
U64=(1<<64)-1
FIELDS=("tick","actor_id","recipient_id","community_id","made","trips","gathered",
        "kind","source","destination","retained_level","wear_before","wear_after",
        "binding_before","wood_before","food_before","food_after","binding_after","wood_after")

def receipts(folder,prefix):
    previous=0
    for row in rows(folder/f"{prefix}.carrying-work.csv",FIELDS):
        r=tuple(uint(row[k],k,U64 if i<7 else 65535) for i,k in enumerate(FIELDS))
        tick,actor,recipient,community,made,trips,gathered,kind,source,dest,level,before,after,binding,wood,food,remaining,b_after,w_after=r
        if (not tick or tick<previous or min(actor,recipient)<3 or actor==recipient or not community or
            not 1<=level<=5 or max(source,dest)>=6000 or abs(source%100-dest%100)+abs(source//100-dest//100)!=1 or
            kind not in (1,2,3) or (kind!=1 and (b_after!=binding or w_after!=wood)) or (kind==1 and (before or after!=8 or not binding or not wood or food!=remaining or b_after!=binding-1 or w_after!=wood-1)) or
            (kind==2 and (not 1<=before<=8 or after!=before-1 or food<14 or remaining!=food-2 or gathered<2)) or
            (kind==3 and (not 1<=before<=8 or after!=before or food!=remaining))):
            raise ValueError("Invalid paid basket transaction")
        previous=tick
        yield r

def paid_rows(folder,prefix):
    for r in receipts(folder,prefix):
        yield r[0],r[1],21

def assemblies(folder,prefix):
    for r in receipts(folder,prefix):
        if r[7]==1:
            yield r[0],r[8],r[13],r[4]

def audit(segments,info):
    if info.get("carrying_version")!="1":
        raise ValueError("Unsupported carrying policy")
    prefix=f"seed-{info['requested_seed']}"
    stock={};made=trips=paid=last=gather=0;levels=Counter()
    for start,end,folder in segments:
        if start!=last:
            raise ValueError("Discontinuous carrying prefix")
        work=((r[0],0,r) for r in receipts(folder,prefix))
        samples=((uint(r["tick"],"tick",U64),1,r) for r in rows(folder/f"{prefix}.carrying-stocks.csv",
            ("tick","kind","tile","remaining","made","trips")))
        services=((uint(r["tick"],"tick",U64),2,r) for r in rows(folder/f"{prefix}.services.csv",("tick","portable_gathered_food")))
        first=final=None
        pending_total=gather
        for tick,group in groupby(merge(work,samples,services,key=lambda x:(x[0],x[1])),key=lambda x:x[0]):
            if not start<=tick<=end:
                raise ValueError("Carrying evidence outside segment")
            observed={};boundary=False;service=None
            for _,kind,r in group:
                if kind==0:
                    if tick==start:
                        raise ValueError("Carrying work outside segment")
                    _,actor,recipient,community,m,t,g,action,source,dest,level,before,after,*_=r
                    if stock.get(source,0)!=before or (action!=1 and dest in stock):
                        raise ValueError("Actual basket custody does not reconcile")
                    if action==1:
                        made+=1;stock[source]=after
                    else:
                        stock.pop(source)
                        if after:stock[dest]=after
                        if action==2:
                            trips+=1
                            if g<pending_total+2:
                                raise ValueError("Carrier food credit regressed")
                            pending_total=g
                    if m!=made or t!=trips:
                        raise ValueError("Carrying cumulative counters disagree")
                    paid+=1;levels[str(level)]+=1
                elif kind==1:
                    tile=uint(r["tile"],"tile",5999);wear=uint(r["remaining"],"wear",8)
                    if uint(r["made"],"made",U64)!=made or uint(r["trips"],"trips",U64)!=trips:
                        raise ValueError("Carrying stock counter mismatch")
                    if r["kind"]=="boundary":
                        if boundary or tile or wear:
                            raise ValueError("Repeated basket boundary")
                        boundary=True
                    elif r["kind"]!="stock" or not boundary or tile in observed or not wear:
                        raise ValueError("Invalid basket stock")
                    else:observed[tile]=wear
                else:
                    if service is not None:
                        raise ValueError("Duplicate carrying food ledger")
                    service=uint(r["portable_gathered_food"],"gathered",U64)
            if boundary:
                if observed!=stock or sum(stock.values())!=8*made-trips or service is None or service<pending_total:
                    raise ValueError("Basket inventory or portable stock credit mismatch")
                first=tick if first is None else first;final=tick;gather=service;pending_total=gather
            elif service is not None:
                raise ValueError("Unaligned basket stock snapshot")
        if first!=start or final!=end:
            raise ValueError("Missing basket segment boundary")
        last=end
    return {"paid_actions":paid,"made":made,"deliveries":trips,"levels":dict(levels)}
