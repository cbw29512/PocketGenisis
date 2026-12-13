#pragma once
#include "livestock.hpp"

namespace genesis::livestock {
// Check the same local transaction at each of at most five candidate tiles.
// Movement is ordinary, one tile at a time; no remote animal or food transfer.
inline bool seek_work(const World& w,const discovery::State& knowledge,
                      const construction::State& sites,const wildlife::Wildlife& wild,
                      const LocalState& s,Citizen& c,bool winter_reserve=false,unsigned index=0) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    if(!ready_pen(w,sites,index)||!founder_policy::may_work(c,w.tick+1)||!discovery::available(c)||
       c.hunger>8||c.thirst>8||!discovery::actor_knows(knowledge,c,discovery::husbandry)) return false;
#else
    if(!ready_pen(w,sites,index)||!is_founder(c)||!discovery::available(c)||
       c.hunger>8||c.thirst>8||!(knowledge.known[c.id-1]&discovery::tech_bit(discovery::husbandry))) return false;
#endif
    const auto pen=sites.sites[construction::enclosure_slot(index)].tile;
    const int px=pen%width,py=pen/width;
    constexpr int dx[]={0,-1,1,0,0},dy[]={0,0,0,-1,1};
    int best=width+height;unsigned priority=4;std::uint16_t target=0;
    for(unsigned i=0;i<5;++i) {
        const int x=px+dx[i],y=py+dy[i];
        if(x<0||x>=width||y<0||y>=height) continue;
        const int d=std::abs(int(c.x)-x)+std::abs(int(c.y)-y);
        if(!d) continue;
        Citizen probe=c;probe.x=static_cast<std::uint16_t>(x);probe.y=static_cast<std::uint16_t>(y);
        const auto task=choose(w,knowledge,sites,wild,s,probe,winter_reserve,index).task;
        if(task==Task::none) continue;
        // Capture/harvest before supplies, then shortest distance and stable tile.
        const unsigned rank=task==Task::capture?0:task==Task::harvest?1:task==Task::store_fodder?3:2;
        const auto tile=construction::location(probe);
        if(rank<priority||(rank==priority&&(d<best||(d==best&&tile<target)))) {
            priority=rank;best=d;target=tile;
        }
    }
    if(priority==4) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return move_toward(w,c,target%width,target/width);
#else
    move_toward(w,c,target%width,target/width);return true;
#endif
}
}
