"""Actual observed wildlife signs, paid tracker work and bounded memory provenance."""
from collections import Counter
from heapq import merge
from observatory_evidence import rows, uint
U64=(1 << 64)-1
FIELDS=("tick","actor_id","recipient_id","community_id","before_expiry","expiry",
        "source_tile","recipient_tile","retained_level","species","count","before_tile_plus_one")
MEMORY=("remembered_prey_tile_plus_one","remembered_prey_expiry")

def receipts(folder,prefix,width,height):
    previous=0
    for row in rows(folder/f"{prefix}.animal-tracking.csv",FIELDS):
        tick,actor,recipient,community,old_expiry,expiry=(uint(row[k],k,U64) for k in FIELDS[:6])
        source,target=(uint(row[k],k,width*height-1) for k in FIELDS[6:8])
        level=uint(row["retained_level"],"level",5)
        species=uint(row["species"],"actual observed prey",4)
        count=uint(row["count"],"observed prey count",64)
        old=uint(row["before_tile_plus_one"],"previous track",width*height)
        if (not tick or tick<previous or min(actor,recipient)<3 or actor==recipient or not community or
                not level or not count or expiry!=tick+100+level or old_expiry>=tick or
                bool(old)!=bool(old_expiry) or abs(source%width-target%width)+abs(source//width-target//width)!=1):
            raise ValueError("Invalid paid animal tracking observation")
        previous=tick
        yield tick,actor,recipient,source+1,expiry,old,old_expiry,level,species,count

def paid_rows(folder,prefix,width,height):
    for tick,actor,*_ in receipts(folder,prefix,width,height):
        yield tick,actor,17

def audit(segments,info):
    if info.get("animal_tracking_version")!="1":
        raise ValueError("Unsupported animal tracking policy")
    prefix=f"seed-{info['requested_seed']}"
    width,height=int(info["map_width"]),int(info["map_height"])
    if min(width,height)<=0:
        raise ValueError("Invalid animal tracking map geometry")
    last=paid=0
    levels=Counter()
    remembered={}
    for start,end,folder in segments:
        if start!=last:
            raise ValueError("Discontinuous animal tracking prefix")
        work=((r[0],0,r) for r in receipts(folder,prefix,width,height))
        def people():
            previous=start
            for r in rows(folder/f"{prefix}.pixels.csv",("tick","event","pixel_id",*MEMORY)):
                if r["event"] not in ("sample","death"):
                    continue
                tick=uint(r["tick"],"tick",U64)
                if tick<previous:
                    raise ValueError("Nonchronological track snapshot")
                previous=tick
                yield tick,1,r
        for tick,kind,r in merge(work,people(),key=lambda x:(x[0],x[1])):
            if not start<=tick<=end:
                raise ValueError("Animal tracking outside published segment")
            if kind==0:
                _,actor,recipient,tile,expiry,old,old_expiry,level,*_=r
                if tick==start or (old and remembered.get(recipient)!=(old,old_expiry)):
                    raise ValueError("Paid observation asserts unrecorded previous track")
                remembered[recipient]=(tile,expiry);paid+=1;levels[str(level)]+=1
            else:
                actor=uint(r["pixel_id"],"Pixel",U64)
                tile=uint(r[MEMORY[0]],"remembered prey tile",width*height)
                expiry=uint(r[MEMORY[1]],"prey expiry",U64)
                if (bool(tile)!=bool(expiry) or (tile and (actor<3 or expiry>tick+105 or
                            remembered.get(actor)!=(tile,expiry)))):
                    raise ValueError("Persisted track lacks actual paid observation")
                # The existing survival owner may clear an arrived or stale
                # mark between samples. Do not invent a journey from loss.
                if not tile or r["event"]=="death":
                    remembered.pop(actor,None)
        last=end
    return {"paid_observations":paid,"levels":dict(levels)}
