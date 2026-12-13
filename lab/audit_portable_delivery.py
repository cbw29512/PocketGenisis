"""Replay real paid foraging deliveries against portable inventory credit."""
from collections import Counter
from observatory_evidence import rows, uint
MAX_U64=(1 << 64)-1
FIELDS=("tick","actor_id","recipient_id","community_id","expiry","gathered_total",
        "source_tile","recipient_tile","retained_level","food_before","food_after")

def receipts(folder,prefix,width,height):
    if width<=0 or height<=0:
        raise ValueError("Invalid portable delivery map")
    prior_tick=prior_total=0
    for r in rows(folder/f"{prefix}.portable-food-deliveries.csv",FIELDS):
        tick,actor,recipient,community,expiry,total=(uint(r[k],k,MAX_U64) for k in FIELDS[:6])
        source,target=(uint(r[k],k,width*height-1) for k in FIELDS[6:8])
        level=uint(r["retained_level"],"level",5)
        before,after=(uint(r[k],k,65535) for k in FIELDS[-2:])
        if (not tick or tick<prior_tick or min(actor,recipient)<3 or actor==recipient or not community or
                total<=prior_total or expiry!=tick+239 or not level or before<=12 or after!=before-1 or
                abs(source%width-target%width)+abs(source//width-target//width)!=1):
            raise ValueError("Invalid paid portable food delivery")
        prior_tick,prior_total=tick,total
        yield tick,actor,recipient,total,level

def paid_rows(folder,prefix,width,height):
    for tick,actor,*_ in receipts(folder,prefix,width,height):
        yield tick,actor,16

def audit(segments,info):
    if info.get("portable_food_delivery_version")!="1":
        raise ValueError("Unsupported portable food delivery evidence")
    width,height=int(info["map_width"]),int(info["map_height"])
    prefix=f"seed-{info['requested_seed']}"
    last_tick=last_total=0
    previous_ledger=(0,0,0,0,0)
    paid=0
    levels=Counter()
    for start,end,folder in segments:
        if start!=last_tick:
            raise ValueError("Discontinuous portable food delivery prefix")
        pending=iter(receipts(folder,prefix,width,height))
        current=next(pending,None)
        first=True
        previous=None
        for row in rows(folder/f"{prefix}.services.csv",("tick","portable_gathered_food",
                "portable_consumed_food","portable_spoiled_food","portable_food","portable_dead_food",
                "portable_external_dead_food")):
            tick=uint(row["tick"],"tick",MAX_U64)
            gather,consume,spoil,live,dead,external=(uint(row[k],k,MAX_U64) for k in
                ("portable_gathered_food","portable_consumed_food","portable_spoiled_food","portable_food","portable_dead_food","portable_external_dead_food"))
            ledger=(gather,consume,spoil,live,dead+external)
            if (not start<=tick<=end or gather!=consume+spoil+live+dead+external or
                any(ledger[i]<previous_ledger[i] for i in (0,1,2,4)) or
                (first and (tick!=start or ledger!=previous_ledger)) or
                (previous is not None and tick<=previous)):
                raise ValueError("Portable food boundary or conservation mismatch")
            seen=last_total
            while current is not None and current[0]<=tick:
                at,actor,recipient,total,level=current
                if not start<at<=end or total<=seen or total>gather:
                    raise ValueError("Paid food receipt lacks actual portable credit")
                seen=total;paid+=1;levels[str(level)]+=1
                current=next(pending,None)
            first=False;previous=tick;last_total=gather;previous_ledger=ledger
        if previous!=end or current is not None:
            raise ValueError("Incomplete portable delivery segment")
        last_tick=end
    return {"paid_deliveries":paid,"levels":dict(levels)}
