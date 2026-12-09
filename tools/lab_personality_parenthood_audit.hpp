#pragma once
#include "../core/personality_parenthood.hpp"
#include "../storage/personality_evidence.hpp"

namespace genesis::lab::parenthood_audit {
namespace d=personality_development;
namespace p=d::parenthood;
// Delivery follows ordinary/disaster mortality and parental injury,
// but precedes the unified late occupational and local conflict phases.
// Reconcile a parent killed by those actual later hazards against the
// immutable current-tick archive, not against an invented living record.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline const Citizen* late_parent(const World& w,std::uint64_t id) noexcept {
    if(w.archive_count>w.archive.size())return nullptr;
    for(auto i=w.archive_count;i;--i){
        const auto& dead=w.archive[i-1];
        if(dead.death_tick!=w.tick)break;
        if(dead.citizen.id!=id)continue;
        return !dead.citizen.health&&
            (dead.cause==DeathCause::accident||dead.cause==DeathCause::violence)?
            &dead.citizen:nullptr;
    }
    return nullptr;
}
#endif
inline bool complete(const World& w,std::uint64_t first,
                     const d::Receipt* records,std::size_t count) noexcept {
    if(first<3||first>w.next_citizen_id||(!records&&count)||
       w.next_citizen_id-first>pregnancy_capacity
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
       +genesis_cohort_size
#endif
       ||count>2*pregnancy_capacity)
        return false;
    std::size_t cursor=0;
    // IDs are allocated by actual delivery in chronological order. Fatal
    // deliveries have no live newborn and no parenthood experience.
    for(auto id=first;id<w.next_citizen_id;++id){
        const auto* child=live_citizen(w,id);
        if(!child)continue;
        if(child->birth_tick!=w.tick||!child->health||
           child->birth_outcome==BirthOutcome::fatal||id>=p::source_tag)return false;
        if(founder_created(*child)){
            if(!valid_origin(*child))return false;
            continue; // Creation is not a biological delivery or parenthood experience.
        }
        for(auto parent_id:{child->parent1,child->parent2}){
            if(parent_id<3)continue;
            const auto* parent=live_citizen(w,parent_id);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(!parent)parent=late_parent(w,parent_id);
            if(!parent)continue;
#else
            if(!parent||!parent->health)continue;
#endif
            if(cursor==count)return false;
            const auto& receipt=records[cursor++];
            const auto& e=receipt.source;
            if(e.pixel_id!=parent_id||e.event_id!=(p::source_tag|id)||
               e.tick!=w.tick||e.experience!=d::Experience::parenthood||
               e.impact!=d::Impact::personal||e.significance!=p::significance||
               e.sequence!=parent->personality_sequence||
               parent->personality_tick!=w.tick||receipt.after!=parent->personality||
               !storage::personality_evidence::valid(receipt,w.seed))return false;
        }
    }
    return cursor==count;
}
}
