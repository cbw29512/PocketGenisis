#pragma once
#include "infrastructure_condition.hpp"
#include "shelter.hpp"

namespace genesis::infrastructure {
// Only shelter service is under this experimental policy. Other building
// types require separate conservation-aware integration.
using Shelters=std::array<Condition,construction::site_count>;
inline bool valid_shelters(const Shelters& conditions,const construction::State& sites,
                          std::uint64_t tick) noexcept {
    for(unsigned k=0;k<conditions.size();++k){
        const auto& c=conditions[k];const auto& s=sites.sites[k];
        if(construction::kind_at(k)==construction::hut&&s.stage==construction::Stage::complete){
            if(!matches(c,s)||c.last_wear>tick||c.last_repair>tick)return false;
        }else if(c.completion||!valid(c))return false;
    }
    return true;
}
inline bool sync_shelters(Shelters& conditions,const construction::State& sites,
                         std::uint64_t tick) noexcept {
    for(unsigned k=0;k<conditions.size();++k){
        const auto& s=sites.sites[k];auto& c=conditions[k];
        if(construction::kind_at(k)!=construction::hut||s.stage!=construction::Stage::complete)continue;
        if(!c.completion&&!initialize(c,s))return false;
        if(!age(c,s,tick))return false;
    }
    return valid_shelters(conditions,sites,tick);
}
// Distribute fractional service slots over a deterministic 100-tick
// window. 99% condition must not instantly halve a two-slot shelter.
inline shelter::ServiceSlots shelter_slots(const Shelters& conditions,std::uint64_t tick) noexcept {
    shelter::ServiceSlots slots{};
    for(unsigned k=0;k<conditions.size();++k){
        const auto& c=conditions[k];
        if(!c.completion||!valid(c))continue;
        const auto scaled=shelter::recovery_slots*c.remaining;
        const auto phase=unsigned((tick%100+k)%100);
        slots[k]=scaled/100+((phase+1)*(scaled%100)/100-phase*(scaled%100)/100);
    }
    return slots;
}
}
