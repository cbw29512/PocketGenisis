#pragma once
#include "farm_distribution.hpp"

namespace genesis::farm_seed_supply {
inline constexpr unsigned reserve=24,batch=4;
// Select a real adjacent non-field stock. No distant resource scan.
inline int source(const World& w,const construction::State& sites,unsigned tile) noexcept {
    if(tile>=w.tiles.size())return -1;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!farm_distribution::accessible(w,tile))return -1;
#endif
    const int x=tile%width,y=tile/width;
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    int best=-1;unsigned most=reserve;
    for(unsigned i=0;i<4;++i){
        const int nx=x+dx[i],ny=y+dy[i];
        if(nx<0||nx>=width||ny<0||ny>=height)continue;
        const auto index=unsigned(ny*width+nx);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!farm_distribution::accessible(w,index))continue;
#endif
        bool field=false;
        for(unsigned j=0;j<construction::field_count;++j){
            const auto& plot=sites.sites[construction::field_slot(j)];
            if(plot.stage==construction::Stage::complete&&plot.tile==index)field=true;
        }
        if(!field&&w.tiles[index].food>most){best=int(index);most=w.tiles[index].food;}
    }
    return best;
}
inline unsigned deliver(World& w,const construction::State& sites,unsigned tile,unsigned target) noexcept {
    const auto donor=source(w,sites,tile);
    if(donor<0)return 0;
    return resource_transfer::move(w.tiles[unsigned(donor)].food,w.tiles[tile].food,reserve,target,batch);
}
}
