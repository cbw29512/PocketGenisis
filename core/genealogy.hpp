#pragma once
#include "world.hpp"

namespace genesis {
// A resolved historical identity; the pointer is borrowed for this validation only.
struct PersonRecord {
    const Citizen* person{};
    bool dead{};
    std::uint64_t death_tick{};
};
struct GenesisChronology {std::uint64_t generations{},last_id{},last_tick{};};
// Full checkpoint boundary: stream stable IDs in creation order. Require
// a complete twenty-member cohort and actual extinction before a new one.
// Lookup may return a borrowed disk scratch record; never retain its pointer.
// This scan runs at full validation/restore, not the trusted replay tick.
template<class Lookup> inline bool valid_genesis_chronology(
    [[maybe_unused]] std::uint64_t next_id,[[maybe_unused]] const Lookup& lookup,
    [[maybe_unused]] GenesisChronology* summary=nullptr) {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    if(next_id<3)return false;
    std::uint64_t generation=0,arrival=0,latest_death=0;
    unsigned remaining=0;
    std::uint64_t generations=0;
    bool prior_living=false;
    for(std::uint64_t id=3;id<next_id;++id){
        const auto record=lookup(id);
        if(!record.person||record.person->id!=id||!valid_origin(*record.person))return false;
        const auto& c=*record.person;
        if(!remaining&&founder_created(c)){
            if(c.genesis_generation_id!=id||next_id-id<genesis_cohort_size||
               (id==3)!=(c.birth_tick==0)||prior_living||
               (generation&&latest_death>c.birth_tick))return false;
            generation=id;arrival=c.birth_tick;remaining=genesis_cohort_size;++generations;
        }
        if(!generation||c.birth_tick<arrival)return false;
        if(remaining){
            if(!founder_created(c)||c.genesis_generation_id!=generation||
               c.birth_tick!=arrival)return false;
            --remaining;
        }else if(founder_created(c))return false;
        if(record.dead){
            if(record.death_tick<c.birth_tick)return false;
            latest_death=std::max(latest_death,record.death_tick);
        }else prior_living=true;
    }
    if(remaining)return false;
    if(summary)*summary={generations,generation,arrival};
    return true;
#else
    return true;
#endif
}
template<class Lookup> inline bool valid_genealogy(const Citizen& c,std::uint64_t observed_tick,
                                    std::uint64_t next_id,const Lookup& lookup) {
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    if(!valid_career_time(c,observed_tick))return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!valid_clothing(c,observed_tick)||!valid_military_service(c,observed_tick)||
       !injury::valid_impairment(c.impairment,c.id,c.birth_tick,observed_tick)||
       c.impairment.percent|| // controlled consequence only until provenance admission
       !military::service::runtime_admitted(c.military_service))return false;
#endif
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
