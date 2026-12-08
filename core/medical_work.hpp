#pragma once
#include "injury_runtime.hpp"
#include "technology_effects.hpp"
#include "care.hpp"

namespace genesis::injury::medical {
// One actual discretionary service by an adult with personally retained
// knowledge and local access. No global unlock, calendar bonus, or free retry.
inline bool treat(runtime::Registry& registry,World& w,
                  const discovery::State& knowledge,Citizen& worker,
                  const founder_policy::Sanctuary* sanctuary) noexcept {
    if(registry.service_fault||!w.tick||!founder_policy::may_work(worker,w.tick)||
       !discovery::available(worker)||is_ill(worker)||
       discovery::inside_sanctuary(worker,sanctuary)||
       !discovery::actor_knows(knowledge,worker,discovery::wound_care)||
       !technology_effects::retained(knowledge,worker,discovery::wound_care).level)return false;
    auto& tile=w.tiles[std::size_t(worker.y)*width+worker.x];
    if(tile.wood<runtime::treatment_wood)return false;
    RecoveryEpisode* chosen=nullptr;
    unsigned lowest=101;
    // Iterate only registered patients. Stable registry/event order breaks ties.
    for(auto& ledger:registry.patients){
        const auto* patient=live_citizen(w,ledger.pixel);
        if(!patient||!patient->health||patient->id==worker.id||
           patient->x!=worker.x||patient->y!=worker.y||
           discovery::inside_sanctuary(*patient,sanctuary))continue;
        for(std::size_t i=0;i<ledger.count;++i){
            auto& e=ledger.active[i];
            if(e.rule!=runtime::rule||e.status!=EpisodeStatus::failed)continue;
            // One separately paid first-aid attempt after failed natural care.
            if(!chosen||patient->health<lowest||
               (patient->health==lowest&&e.severity>chosen->severity)){
                chosen=&e;lowest=patient->health;
            }
        }
    }
    if(!chosen)return false;
    auto next=*chosen;
    const auto policy=recovery_policy(runtime::first_aid_row,next.severity);
    if(!valid_recovery_policy(policy)||policy.duration_ticks>UINT64_MAX-w.tick)return false;
    next.rule=runtime::first_aid_rule;next.care_level=1;
    next.provider=worker.id;next.treatment_tick=w.tick;
    next.due=w.tick+policy.duration_ticks;next.winning_faces=policy.winning_faces;
    next.status=EpisodeStatus::pending;next.assessed_tick=0;next.assessment_roll=recovery_faces;
    if(!valid_episode(next))return false;
    return career::registry::admit_project(career::registry::Role::wound_caregiver,
        worker,w.tick,[&]() noexcept {
            if(!runtime::publish({runtime::Kind::treated,w.tick,next,{}})){
                registry.service_fault=true;return false;
            }
            // Existing wood stock pays for a simple dressing/splint abstraction.
            // The work action is spent; no food, water, or health is created.
            tile.wood-=runtime::treatment_wood;worker.action=Action::care;
            *chosen=next;return true;
        });
}
}
