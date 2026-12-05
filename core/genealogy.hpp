#pragma once
#include "world.hpp"

namespace genesis {
// A resolved historical identity; the pointer is borrowed for this validation only.
struct PersonRecord {
    const Citizen* person{};
    bool dead{};
    std::uint64_t death_tick{};
};
// Full checkpoint boundary: every creation cohort has exactly twenty
// contiguous identities with the same origin and arrival tick. Lookup may
// return a borrowed disk scratch record; copy keys before the next lookup.
template<class Lookup> inline bool valid_genesis_group(
    const Citizen& c,[[maybe_unused]] std::uint64_t next_id,
    [[maybe_unused]] const Lookup& lookup) {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    if(!founder_created(c))return c.parent1!=1||c.parent2!=2;
    if(!valid_origin(c))return false;
    const auto first=c.genesis_generation_id,tick=c.birth_tick,id=c.id;
    if(first>=next_id||next_id-first<genesis_cohort_size||
       (first==3)!=(tick==0))return false;
    const auto matches=[&](std::uint64_t member){
        const auto p=lookup(member);
        return p.person&&p.person->id==member&&valid_origin(*p.person)&&
            p.person->genesis_generation_id==first&&p.person->birth_tick==tick;
    };
    if(id!=first)return matches(first);
    for(unsigned i=0;i<genesis_cohort_size;++i)
        if(!matches(first+i))return false;
#else
    (void)c;
#endif
    return true;
}
template<class Lookup> inline bool valid_genealogy(const Citizen& c,std::uint64_t observed_tick,
                                    std::uint64_t next_id,const Lookup& lookup) {
    auto parent_valid=[&](std::uint64_t id) {
        if(id==1||id==2) return true;
        if(id<3||id>=c.id) return false;
        const auto p=lookup(id);
        return p.person&&p.person->birth_tick<=c.birth_tick&&
               biological_age_years(*p.person,c.birth_tick)>=18&&
               (!p.dead||p.death_tick>=c.birth_tick);
    };
    if(!parent_valid(c.parent1)||!parent_valid(c.parent2)) return false;
    if(!c.guardian_id) return c.guardian_since_tick==0;
    const auto id=c.guardian_id,since=c.guardian_since_tick;
    if(id>=next_id||id==c.id||id==c.parent1||id==c.parent2||c.parent1<=2||
       since<c.birth_tick||since>observed_tick||biological_age_years(c,since)>=2) return false;
    for(auto parent:{c.parent1,c.parent2}) {
        const auto p=lookup(parent);
        if(!p.person||!p.dead||p.death_tick>since) return false;
    }
    if(id<=2) return true;
    const auto g=lookup(id);
    return g.person&&g.person->birth_tick<=since&&biological_age_years(*g.person,since)>=18&&
           (!g.dead||g.death_tick>=since);
}
} // namespace genesis
