#pragma once
#include "../core/personality_parenthood.hpp"
#include "../storage/personality_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/military_war_transaction.hpp"
#endif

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
            (dead.cause==DeathCause::accident||dead.cause==DeathCause::violence||
             (dead.cause==DeathCause::warfare&&dead.event_kind==DeathEventKind::strategic_warfare))?
            &dead.citizen:nullptr;
    }
    return nullptr;
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A later war experience may advance the same parent's sequence exactly
// once. Verify the actual admitted batch, the predecessor and final state;
// never excuse a mismatched parenthood receipt merely because a war exists.
inline bool matches_final(const World& w,const Citizen& parent,const d::Receipt& prior,
        const military::war::Batch* war) noexcept {
    if(prior.source.sequence==parent.personality_sequence&&
       prior.after==parent.personality&&parent.personality_tick==w.tick)return true;
    if(!war||!war->assessment.accepted||war->assessment.tick!=w.tick||
       !war->event||war->event!=military::war::event_id(war->assessment.incident)||
       war->size>war->rows.size()||!parent.health||
       prior.source.sequence==UINT64_MAX)return false;
    const military::war::Row* found=nullptr;
    for(std::size_t i=0;i<war->size;++i){
        const auto& row=war->rows[i];
        if(row.member.pixel!=parent.id)continue;
        if(found)return false;
        found=&row;
    }
    if(!found)return false;
    const auto& next=found->experience;
    return next.valid&&next.source.pixel_id==parent.id&&next.source.event_id==war->event&&
        next.source.tick==w.tick&&next.source.experience==d::Experience::warfare_survival&&
        next.source.sequence==prior.source.sequence+1&&next.before==prior.after&&
        next.source.sequence==parent.personality_sequence&&next.after==parent.personality&&
        parent.personality_tick==w.tick&&found->hit.health_after&&parent.health&&
        storage::personality_evidence::valid(next,w.seed);
}
#endif
inline bool complete(const World& w,std::uint64_t first,
                     const d::Receipt* records,std::size_t count
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                     ,const military::war::Batch* war=nullptr
#endif
                     ) noexcept {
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
               !matches_final(w,*parent,receipt,war)||
#else
               e.sequence!=parent->personality_sequence||
               parent->personality_tick!=w.tick||receipt.after!=parent->personality||
#endif
               !storage::personality_evidence::valid(receipt,w.seed))return false;
        }
    }
    return cursor==count;
}
}
