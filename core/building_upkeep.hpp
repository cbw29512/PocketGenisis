#pragma once
#include "shelter_condition.hpp"

namespace genesis::infrastructure {
// Bounded first management pilot: actual local qualified founders maintain
// existing huts. A record identifies the last repairer, not an owner or
// a permanently appointed manager. No free maintenance or remote labor.
inline constexpr unsigned maintenance_threshold=90;
struct Upkeep {
    std::array<std::uint64_t,construction::site_count> last_worker{};
};
inline bool valid_upkeep(const Upkeep& u,const Shelters& conditions) noexcept {
    for(unsigned k=0;k<u.last_worker.size();++k){
        const auto worker=u.last_worker[k];
        if(worker>2||bool(worker)!=bool(conditions[k].last_repair))return false;
    }
    return true;
}
inline int maintenance_target(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Shelters& conditions,const Citizen& worker) noexcept {
    if(!is_founder(worker)||!discovery::available(worker)||
       !(knowledge.known[worker.id-1]&discovery::tech_bit(discovery::shelter)))return -1;
    int best=-1,distance=9;
    for(unsigned k=0;k<conditions.size();++k){
        const auto& c=conditions[k];const auto& site=sites.sites[k];
        if(construction::kind_at(k)!=construction::hut||!matches(c,site)||
           !c.remaining||c.remaining>maintenance_threshold||site.tile>=w.tiles.size())continue;
        const auto& stock=w.tiles[site.tile];
        if(!stock.wood||!stock.stone)continue;
        const int d=std::abs(int(worker.x)-int(site.tile%width))+
                    std::abs(int(worker.y)-int(site.tile/width));
        if(d<distance){distance=d;best=int(k);}
    }
    return best;
}
// Executed during the existing discretionary action, after survival, care,
// rest and existing reserved work. Repair uses existing shared primitive.
// At a wear boundary the pre-aged state may refer to the upcoming tick;
// defer rather than repair against a future condition timestamp.
inline bool maintain(World& w,const discovery::State& knowledge,
        const construction::State& sites,Shelters& conditions,Upkeep& upkeep,Citizen& worker) noexcept {
    const auto k=maintenance_target(w,knowledge,sites,conditions,worker);
    if(k<0)return false;
    const auto slot=unsigned(k);
    const auto tile=sites.sites[slot].tile;
    if(construction::location(worker)!=tile){
        if(worker.hunger>8||worker.thirst>8)return false;
        move_toward(worker,tile%width,tile/width);return true;
    }
    if(!repair(w,knowledge,sites,slot,worker,conditions[slot]))return false;
    upkeep.last_worker[slot]=worker.id;
    worker.action=Action::maintain;
    return true;
}
}
