#pragma once
#include "injury_runtime.hpp"
#include "technology_effects.hpp"
#include "care.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "land_movement.hpp"
#endif

namespace genesis::injury::medical {
inline constexpr unsigned service_demand_version=1;
// One live opportunity, not a new patient or second episode owner. The
// same scan supplies the demand signal and the paid transaction.
struct Offer {
    std::uint64_t patient{},event{};
    unsigned pressure{},health{},released_permanent{};
    RecoveryEpisode next{};
};
inline Offer offer(const runtime::Registry& registry,const World& w,
                  const discovery::State& knowledge,const Citizen& worker,
                  const founder_policy::Sanctuary* sanctuary) noexcept {
    if(registry.service_fault||!runtime::sink||w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||
       worker.x>=width||worker.y>=height||
       !discovery::available(worker)||is_ill(worker)||
       discovery::inside_sanctuary(worker,sanctuary)||
       !discovery::actor_knows(knowledge,worker,discovery::wound_care))return {};
    const auto retained=technology_effects::retained(knowledge,worker,discovery::wound_care);
    if(!retained.level)return {};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Do not consume the researcher's reserved labor or offer treatment
    // on an inaccessible water tile. Higher priority survival stays first.
    if(discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||!work_accident::available()||
       !career::work_time::can_credit(worker.career_time,
          unsigned(career::registry::Role::wound_caregiver),w.tick+1))return {};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto care_level=retained.level;
#else
    constexpr unsigned care_level=1;
#endif
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::wound_care)))return {};
    const auto& tile=w.tiles[std::size_t(worker.y)*width+worker.x];
    if(tile.wood<runtime::treatment_wood)return {};
    // Survival executes before the clock advances: evidence belongs to
    // the tick being committed, including the first tick of a new segment.
    const auto service_tick=w.tick+1;
    const RecoveryEpisode* chosen=nullptr;
    unsigned lowest=101,need=0;
    // Iterate only registered patients. Stable registry/event order breaks ties.
    for(const auto& ledger:registry.patients){
        const auto* patient=live_citizen(w,ledger.pixel);
        if(!patient||!patient->health||patient->id==worker.id||
           patient->x!=worker.x||patient->y!=worker.y||
           discovery::inside_sanctuary(*patient,sanctuary))continue;
        unsigned outstanding{};
        if(!runtime::wound_total(ledger,patient->health,outstanding))continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        unsigned permanent=0;
        for(const auto& e:ledger.active)if(e.status==EpisodeStatus::failed)permanent+=e.wound_points;
        if(permanent!=patient->permanent_wound_points)continue;
#endif
        for(std::size_t i=0;i<ledger.active.size();++i){
            const auto& e=ledger.active[i];
            if(e.rule!=runtime::rule||(e.status!=EpisodeStatus::failed&&
               e.status!=EpisodeStatus::pending))continue;
            const auto aid=runtime::first_aid_policy(e.severity,care_level);
            if(!valid_recovery_policy(aid)||aid.duration_ticks>UINT64_MAX-service_tick)continue;
            // Early treatment replaces an unconsumed natural assessment only
            // when its actual completion would be no later. Never roll both.
            if(e.status==EpisodeStatus::pending&&service_tick+aid.duration_ticks>e.due)continue;
            need=std::min(100u,need+e.wound_points);
            if(!chosen||patient->health<lowest||
               (patient->health==lowest&&e.severity>chosen->severity)){
                chosen=&e;lowest=patient->health;
            }
        }
    }
    if(!chosen)return {};
    auto next=*chosen;
    const auto policy=runtime::first_aid_policy(next.severity,care_level);
    if(!valid_recovery_policy(policy)||policy.duration_ticks>UINT64_MAX-service_tick)return {};
    next.rule=runtime::first_aid_rule;next.care_level=care_level;
    next.provider=worker.id;next.treatment_tick=service_tick;
    next.due=service_tick+policy.duration_ticks;next.winning_faces=policy.winning_faces;
    next.status=EpisodeStatus::pending;next.assessed_tick=0;next.assessment_roll=recovery_faces;
    if(!valid_episode(next))return {};
    return {chosen->pixel,chosen->event,need*100,lowest,
            chosen->status==EpisodeStatus::failed?chosen->wound_points:0u,next};
}
// One actual discretionary service by an adult with personally retained
// knowledge and local access. Re-evaluate at commit, not the stale offer.
inline bool treat(runtime::Registry& registry,World& w,
                  const discovery::State& knowledge,Citizen& worker,
                  const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto chosen=offer(registry,w,knowledge,worker,sanctuary);
    if(!chosen.patient)return false;
    auto patient_at=runtime::find(registry,chosen.patient);
    auto* patient=runtime::patient(w,chosen.patient);
    if(!patient||patient_at==registry.patients.end()||patient_at->pixel!=chosen.patient)return false;
    auto at=std::find_if(patient_at->active.begin(),patient_at->active.end(),
        [&](const RecoveryEpisode& episode) noexcept {return episode.event==chosen.event;});
    if(at==patient_at->active.end())return false;
    auto& tile=w.tiles[std::size_t(worker.y)*width+worker.x];
    const auto service_tick=w.tick+1;
    const auto& next=chosen.next;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(chosen.released_permanent>patient->permanent_wound_points)return false;
#endif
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
            *at=next;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            // A failed natural episode is now pending real treatment. Its
            // unresolved damage and health stay unchanged; only the derived
            // *failed* summary changes, or the later assessment rejects it.
            patient->permanent_wound_points=static_cast<std::uint8_t>(
                patient->permanent_wound_points-chosen.released_permanent);
#endif
            return true;
        });
}
}
