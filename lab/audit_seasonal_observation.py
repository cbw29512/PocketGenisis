"""Actual paid seasonal observations and persisted store-local memory."""
from collections import Counter
from heapq import merge
from observatory_evidence import rows,uint
U64=(1<<64)-1
YEAR=43200
FIELDS=("tick","actor_id","community_id","building_local_id","previous_tick",
    "store_index","tile","season","retained_level","food","previous_food")
BOOK=tuple(k for i in range(4) for k in (f"season_{i}_tick",f"season_{i}_food"))

def local_season(tick,tile,width,height):
    global_season=(tick%YEAR)//(YEAR//4)
    return (global_season+2)%4 if 2*(tile//width)>height-1 else global_season

def receipts(folder,prefix,width,height):
    prior=0
    for row in rows(folder/f"{prefix}.seasonal-observations.csv",FIELDS):
        v=tuple(uint(row[k],k,U64) for k in FIELDS)
        tick,actor,community,building,old,store,tile,season,level,food,old_food=v
        if (not tick or tick<prior or actor<3 or not community or not 0<building<=tick or store>=8 or
                tile>=width*height or season!=local_season(tick,tile,width,height) or
                not 1<=level<=5 or max(food,old_food)>65535 or
                (old and (old>=tick or old//YEAR>=tick//YEAR or local_season(old,tile,width,height)!=season)) or
                (not old and old_food)):
            raise ValueError("Invalid paid seasonal observation")
        prior=tick
        yield v

def paid_rows(folder,prefix,width,height):
    for r in receipts(folder,prefix,width,height):yield r[0],r[1],19

def audit(segments,info):
    if info.get("seasonal_observation_version")!="1":
        raise ValueError("Unsupported seasonal observation policy")
    prefix=f"seed-{info['requested_seed']}";width,height=int(info["map_width"]),int(info["map_height"])
    if min(width,height)<=0:raise ValueError("Invalid seasonal observation geometry")
    store_count=int(info["food_store_count"])
    if not 1<=store_count<=8:raise ValueError("Invalid seasonal store count")
    books={};identities={};paid=0;levels=Counter()
    last=segments[0][0] if segments else 0
    for start,end,folder in segments:
        if start!=last:raise ValueError("Discontinuous seasonal evidence")
        def snapshots():
            for r in rows(folder/f"{prefix}.food-stocks.csv",("tick","store_index","building_local_id","tile",*BOOK)):
                yield uint(r["tick"],"snapshot tick",U64),1,r
        edits=((r[0],0,r) for r in receipts(folder,prefix,width,height))
        first_frame=last_frame=None;seen=set()
        for tick,kind,r in merge(edits,snapshots(),key=lambda v:(v[0],v[1])):
            if not start<=tick<=end:raise ValueError("Seasonal observation outside segment")
            if kind==0:
                _,actor,community,building,old,store,tile,season,level,food,old_food=r
                if store>=store_count or tick==start or (store in identities and identities[store]!=(building,tile)):
                    raise ValueError("Observation lacks actual physical store identity")
                key=(store,season)
                if books.get(key,(0,0))!=(old,old_food):
                    raise ValueError("Seasonal observation predecessor differs from persisted book")
                identities[store]=(building,tile);books[key]=(tick,food);paid+=1;levels[str(level)]+=1
            else:
                store=uint(r["store_index"],"store",store_count-1)
                if tick!=last_frame:
                    if last_frame is not None and (len(seen)!=store_count or tick<=last_frame):
                        raise ValueError("Incomplete seasonal memory frame")
                    if first_frame is None:first_frame=tick
                    last_frame=tick;seen=set()
                if store in seen:raise ValueError("Duplicate seasonal store boundary")
                seen.add(store)
                building=uint(r["building_local_id"],"building",U64)
                tile=uint(r["tile"],"store tile",width*height-1)
                if store in identities and identities[store]!=(building,tile):
                    raise ValueError("Seasonal store identity changed")
                if building:identities[store]=(building,tile)
                for season in range(4):
                    actual=(uint(r[f"season_{season}_tick"],"observed tick",U64),
                            uint(r[f"season_{season}_food"],"observed stock",65535))
                    if actual!=books.get((store,season),(0,0)):
                        raise ValueError("Seasonal store memory differs from actual observation replay")
        if first_frame!=start or last_frame!=end or len(seen)!=store_count:
            raise ValueError("Missing seasonal memory boundaries")
        last=end
    return {"paid_observations":paid,"levels":dict(levels)}
