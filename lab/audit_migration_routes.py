"""Paid sharing of an existing remembered route, not evidence of resource creation."""
from collections import Counter
from heapq import merge
from itertools import groupby
from observatory_evidence import rows,uint

U64=(1 << 64)-1
FIELDS=("tick","actor_id","recipient_id","community_id","guide_tile","recipient_tile",
        "destination_tile","retained_level","water","need")

def receipts(folder,prefix,width,height):
    if min(width,height)<=0:
        raise ValueError("Invalid route map geometry")
    def distance(a,b):
        return abs(a%width-b%width)+abs(a//width-b//width)
    previous=0
    seen=set()
    for row in rows(folder/f"{prefix}.migration-routes.csv",FIELDS):
        tick,actor,recipient,community=(uint(row[k],k,U64) for k in FIELDS[:4])
        guide,target,dest=(uint(row[k],k,width*height-1) for k in FIELDS[4:7])
        level,water,need=(uint(row[k],k,m) for k,m in zip(FIELDS[7:],(5,1,100)))
        if tick!=previous:
            seen.clear()
        if (not tick or tick<previous or min(actor,recipient)<3 or actor==recipient or
                not community or not level or need<12 or distance(guide,target)>1 or
                dest==guide or distance(target,dest)<=1 or (recipient,water) in seen):
            raise ValueError("Invalid paid route guidance")
        seen.add((recipient,water))
        previous=tick
        yield tick,actor,recipient,community,guide,target,dest,level,water,need

def paid_rows(folder,prefix,width,height):
    for tick,actor,*_ in receipts(folder,prefix,width,height):
        yield tick,actor,20

def audit(segments,info):
    if info.get("migration_routes_version")!="1":
        raise ValueError("Unsupported route guidance policy")
    prefix=f"seed-{info['requested_seed']}"
    width,height=int(info["map_width"]),int(info["map_height"])
    last=paid=0
    levels=Counter()
    for start,end,folder in segments:
        if start!=last:
            raise ValueError("Discontinuous route guidance prefix")
        admission=((r[0],0,r) for r in receipts(folder,prefix,width,height))
        memory=("remembered_food_tile_plus_one","remembered_water_tile_plus_one")
        def samples():
            previous=start
            for r in rows(folder/f"{prefix}.pixels.csv",("tick","event","pixel_id",*memory)):
                if r["event"] not in ("sample","death"):
                    continue
                tick=uint(r["tick"],"sample tick",U64)
                if tick<previous or tick>end:
                    raise ValueError("Route memory sample outside committed segment")
                previous=tick
                yield tick,1,r
        for tick,group in groupby(merge(admission,samples(),key=lambda r:r[0]),key=lambda r:r[0]):
            expected={}
            snapshots=[]
            for _,kind,r in group:
                if kind==0:
                    if not start<tick<=end:
                        raise ValueError("Route guidance outside committed segment")
                    _,actor,recipient,community,guide,target,dest,level,water,need=r
                    expected[(actor,water)]=dest+1
                    expected[(recipient,water)]=dest+1
                    paid+=1;levels[str(level)]+=1
                else:
                    snapshots.append(r)
            for r in snapshots:
                actor=uint(r["pixel_id"],"Pixel",U64)
                for water,key in enumerate(memory):
                    if (actor,water) in expected and uint(r[key],key,width*height)!=expected[(actor,water)]:
                        raise ValueError("Paid guidance disagrees with actual observed route memory")
        last=end
    return {"paid_guidance":paid,"levels":dict(levels)}
