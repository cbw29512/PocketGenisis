#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military exit review belongs to the unified lab profile"
#endif
#include "military_service_runtime.hpp"

namespace genesis::military::runtime {
enum class Departure : std::uint8_t { ineligible,remained,deserted };
struct ExitPolicy {
    std::uint64_t interval{};
    probability::BasisPoints baseline{};
    std::int64_t modifier{};
};
// A shortage may affect the configured modifier, but actual ration
// readiness and current government consent are not required to leave.
// One bounded voluntary decision consumes the shared action opportunity;
// no new paid work or combat casualty is credited.
inline Departure consider_exit(equipment::Stock& stock,World& w,Citizen& person,
        const ExitPolicy& p,const founder_policy::Sanctuary* eden) noexcept {
    if(!p.interval||p.baseline<100||p.baseline>=probability::full||
       !eden||!founder_policy::valid(*eden)||!project_labor::active||
       !equipment::valid_custody(stock,w)||live_citizen(w,person.id)!=&person||
       !person.health||person.action!=Action::idle||person.x>=width||person.y>=height||
       !land_walkable(w,person.x,person.y)||founder_policy::contains(*eden,person.x,person.y)||
       !valid_military_service(person,w.tick)||!valid_career_time(person,w.tick))
        return Departure::ineligible;
    const auto& b=person.military_service;
    const auto slot=live_slot(w,person.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot]||b.status!=service::Status::active||
       w.tick<=b.enlisted||w.tick-b.enlisted<p.interval||
       b.last_action>=w.tick||person.career_time.last_tick>=w.tick||
       (b.exit_checked&&(b.exit_checked>=w.tick||w.tick-b.exit_checked<p.interval))||
       !service::exit_replay(b,w.seed,person.id))return Departure::ineligible;
    const auto exposure=technology_effects::signed_exposure(true,
        technology_effects::Die::d100,p.baseline,p.modifier);
    if(!exposure.effective_faces||exposure.effective_faces>=100)return Departure::ineligible;
    auto next=b;
    next.exit_checked=w.tick;next.exit_organization=b.organization;next.exit_enlisted=b.enlisted;
    next.exit_faces=static_cast<std::uint8_t>(exposure.effective_faces);
    next.exit_roll=static_cast<std::uint8_t>(service::exit_draw(
        w.seed,person.id,b.organization,b.enlisted,w.tick));
    const bool leaves=probability::succeeds_on<100>(next.exit_roll,next.exit_faces);
    if(leaves){
        // Controlled abandonment policy: actual items stay at the
        // departure location, not magically at the former council.
        if(!service::end(next,w.tick,service::Status::deserted)||
           !equipment::finish_service(stock,w,person,next,eden))return Departure::ineligible;
    }else{
        auto staged=person;staged.military_service=next;
        if(!valid_military_service(staged,w.tick))return Departure::ineligible;
        person.military_service=next;
    }
    project_labor::used(w,person.id);
    return leaves?Departure::deserted:Departure::remained;
}
}
