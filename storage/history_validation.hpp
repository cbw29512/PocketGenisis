#pragma once
#include "resident_deaths.hpp"

namespace genesis::storage {
namespace detail {
// Prefer the authoritative resident records before querying the historical
// prefix. The external adapter may require a disk read for each lookup.
template<class Index>
inline PersonRecord history_person(const World& w,const Index& index,
                                   const ResidentDeaths& resident,std::uint64_t id) {
    if(const auto* c=live_citizen(w,id))return {c,false,0};
    if(const auto* d=resident.find(w,id))return {&d->citizen,true,d->death_tick};
    if(const auto* d=index.find(id))return {&d->citizen,true,d->death_tick};
    return {};
}
// Resident validation assumes the external prefix was independently verified.
// Do not relax any identity, chronology, health or pregnancy invariant.
template<class Index>
inline bool validate_resident(const World& w,const Index& index,ResidentDeaths& resident) {
    if(w.seed!=index.seed()||w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
       w.next_citizen_id<3||index.count()>w.next_citizen_id-3||
       w.next_citizen_id-3-index.count()!=w.descendant_count+w.archive_count||
       !valid_founders(w))return false;
    if(!resident.build(w))return false;
    auto mortal=[&](const Citizen& c) {
        return c.id>=3&&c.id<w.next_citizen_id&&valid_pair(c.parent1,c.parent2)&&c.parent2<c.id&&
               valid_arrival(c,w.tick)&&
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
               c.last_conception_tick<=w.tick&&
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
               c.personality_tick<=w.tick&&
#endif
               c.lifespan_years>=60&&c.lifespan_years<=80&&valid_agent(c);
    };
    std::uint64_t previous=2;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(!mortal(c)||c.id<=previous||!c.health||c.birth_outcome==BirthOutcome::fatal||index.find(c.id))return false;
        if(life_stage(c,w.tick)<LifeStage::adult&&c.purpose!=Purpose::none)return false;
        previous=c.id;
    }
    const auto* last=index.last();
    for(std::size_t i=0;i<w.archive_count;++i){
        const auto& d=w.archive[i];const auto& c=d.citizen;
        if(!mortal(c)||d.death_tick<c.birth_tick||d.death_tick>w.tick||index.find(c.id)||live_citizen(w,c.id)||
           !valid_death_outcome(d))return false;
        if(last&&(d.death_tick<last->death_tick||(d.death_tick==last->death_tick&&c.id<=last->citizen.id)))return false;
        last=&d;
    }
    auto lookup=[&](std::uint64_t id){return history_person(w,index,resident,id);};
    for(std::size_t i=0;i<w.archive_count;++i){
        const auto& d=w.archive[i];
        if(!valid_genealogy(d.citizen,d.death_tick,w.next_citizen_id,lookup))return false;
    }
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(!valid_genealogy(w.descendants[i],w.tick,w.next_citizen_id,lookup))return false;
    return valid_gestations(w);
}
}
template<class Index> inline bool valid_resident_history(const World& w,const Index& index) {
    ResidentDeaths resident{};
    return detail::validate_resident(w,index,resident);
}
// Full checkpoint audit checks every external record as well as the tail.
// Index.visit enumerates increasing IDs, as required by archive fingerprinting.
template<class Index> inline bool valid_history_view(const World& w,const Index& index) {
    ResidentDeaths resident{};
    if(!detail::validate_resident(w,index,resident))return false;
    auto lookup=[&](std::uint64_t id){return detail::history_person(w,index,resident,id);};
    // Full external audit (not per-tick ReplayLineage cache validation).
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(!valid_genesis_group(w.descendants[i],w.next_citizen_id,lookup))return false;
    for(std::size_t i=0;i<w.archive_count;++i)
        if(!valid_genesis_group(w.archive[i].citizen,w.next_citizen_id,lookup))return false;
#endif
    std::uint64_t prior=2,seen=0;
    const bool complete=index.visit([&](const DeathRecord& d){
        const auto& c=d.citizen;
        if(c.id<=prior||seen>=index.count())return false;
        prior=c.id;++seen;
        return c.id<w.next_citizen_id&&valid_pair(c.parent1,c.parent2)&&
               c.parent2<c.id&&valid_arrival(c,w.tick)&&
               c.lifespan_years>=60&&c.lifespan_years<=80&&valid_agent(c)&&
               d.death_tick<=w.tick&&valid_death_outcome(d)&&
               valid_genealogy(c,d.death_tick,w.next_citizen_id,lookup)&&
               valid_genesis_group(c,w.next_citizen_id,lookup);
    });
    return complete&&seen==index.count();
}
} // namespace genesis::storage
