#pragma once
#include "injury_runtime.hpp"
#include "technology_effects.hpp"
#include "care.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "land_movement.hpp"
#endif

namespace genesis::injury::medical {
// One actual discretionary service by an adult with personally retained
// knowledge and local access. No global unlock, calendar bonus, or free retry.
inline bool treat(runtime::Registry& registry,World& w,
                  const discovery::State& knowledge,Citizen& worker,
                  const founder_policy::Sanctuary* sanctuary) noexcept {
    if(registry.service_fault||w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||
       worker.x>=width||worker.y>=height||
       !discovery::available(worker)||is_ill(worker)||
       discovery::inside_sanctuary(worker,sanctuary)||
       !discovery::actor_knows(knowledge,worker,discovery::wound_care)||
       !technology_effects::retained(knowledge,worker,discovery::wound_care).level)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Do not consume the researcher's reserved labor or offer treatment
    // on an inaccessible water tile. Higher priority survival stays first.
    if(discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||!work_accident::available())return false;
#endif
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::wound_care)))return false;
    auto& tile=w.tiles[std::size_t(worker.y)*width+worker.x];
    if(tile.wood<runtime::treatment_wood)return false;
    // Survival executes before the clock advances: evidence belongs to
    // the tick being committed, including the first tick of a new segment.
    const auto service_tick=w.tick+1;
    RecoveryEpisode* chosen=nullptr;
    unsigned lowest=101;
    // Iterate only registered patients. Stable registry/event order breaks ties.
    for(auto& ledger:registry.patients){
        const auto* patient=live_citizen(w,ledger.pixel);
        if(!patient||!patient->health||patient->id==worker.id||
           patient->x!=worker.x||patient->y!=worker.y||
           discovery::inside_sanctuary(*patient,sanctuary))continue;
        for(std::size_t i=0;i<ledger.active.size();++i){
            auto& e=ledger.active[i];
            if(e.rule!=runtime::rule||(e.status!=EpisodeStatus::failed&&
               e.status!=EpisodeStatus::pending))continue;
            const auto aid=recovery_policy(runtime::first_aid_row,e.severity);
            if(!valid_recovery_policy(aid)||aid.duration_ticks>UINT64_MAX-service_tick)continue;
            // Early treatment replaces an unconsumed natural assessment only
            // when its actual completion would be no later. Never roll both.
            if(e.status==EpisodeStatus::pending&&service_tick+aid.duration_ticks>e.due)continue;
            if(!chosen||patient->health<lowest||
               (patient->health==lowest&&e.severity>chosen->severity)){
                chosen=&e;lowest=patient->health;
            }
        }
    }
    if(!chosen)return false;
    auto next=*chosen;
    const auto policy=recovery_policy(runtime::first_aid_row,next.severity);
    if(!valid_recovery_policy(policy)||policy.duration_ticks>UINT64_MAX-service_tick)return false;
    next.rule=runtime::first_aid_rule;next.care_level=1;
    next.provider=worker.id;next.treatment_tick=service_tick;
    next.due=service_tick+policy.duration_ticks;next.winning_faces=policy.winning_faces;
    next.status=EpisodeStatus::pending;next.assessed_tick=0;next.assessment_roll=recovery_faces;
    if(!valid_episode(next))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The same committed recovery receipt is the career and hazard proof.
    // Use the completed tick, because survival runs before clock advance.
    return career::registry::admit_paid_task(career::registry::Role::wound_caregiver,
        worker,service_tick,[&]() noexcept {
#else
    return career::registry::admit_project(career::registry::Role::wound_caregiver,
        worker,w.tick,[&]() noexcept {
#endif
            if(!runtime::publish({runtime::Kind::treated,service_tick,next,{}})){
                registry.service_fault=true;return false;
            }
            // Existing wood stock pays for a simple dressing/splint abstraction.
            // The work action is spent; no food, water, or health is created.
            tile.wood-=runtime::treatment_wood;worker.action=Action::care;
            *chosen=next;return true;
        });
}
}
