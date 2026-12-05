#pragma once
#include "housing_occupancy.hpp"
#include "thermal_context.hpp"

namespace genesis::thermal {
// At most two claimed beds per hut. Derive a bounded snapshot before care
// resets action fields; no population scan or saved indoor flag is needed.
// This is a conservative rest-on-home-tile proxy, not actual indoor geometry.
struct ShelterSnapshot {
    std::array<ShelterSample,construction::site_count*housing::beds_per_hut> records{};
    std::size_t count{};
    ShelterView view() const noexcept {return {records.data(),count};}
};
inline ShelterSnapshot capture_shelters(const World& w,const construction::State& sites,
        const infrastructure::Shelters& conditions,const housing::State& residences) noexcept {
    ShelterSnapshot result{};
    for(unsigned slot=0;slot<sites.sites.size();++slot){
        if(!housing::usable(sites,conditions,slot))continue;
        const auto tile=sites.sites[slot].tile;
        if(tile>=w.tiles.size())continue;
        for(const auto& bed:residences.beds[slot]){
            if(!bed.id)continue;
            const auto* c=live_citizen(w,bed.id);
            if(!c||!c->health||c->action!=Action::rest||
               c->x>=width||c->y>=height||construction::location(*c)!=tile)continue;
            result.records[result.count++]={c->id,tile,conditions[slot].remaining};
        }
    }
    std::sort(result.records.begin(),result.records.begin()+result.count,
        [](const ShelterSample& a,const ShelterSample& b){return a.id<b.id;});
    return result;
}
}
