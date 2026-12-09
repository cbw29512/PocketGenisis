#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military labor belongs to the unified laboratory profile"
#endif
#include "world.hpp"
#include "project_labor.hpp"
#include "founder_policy.hpp"
#include "portable_supplies.hpp"
#include "disease.hpp"

namespace genesis::military::labor {
// Reuse the actual late project claim; never create another paid clock.
// This adapter does not enlist, manufacture, supply, or promote anyone.
inline constexpr unsigned version=4;
inline bool eligible(const World& w,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return c.id>=3&&c.health&&live_citizen(w,c.id)==&c&&
        valid_diseases(c)&&!is_ill(c)&&
        c.birth_tick<=w.tick&&biological_age_years(c,w.tick)>=18&&c.action==Action::idle&&
        c.hunger<12&&c.thirst<12&&
        valid_military_service(c,w.tick)&&valid_career_time(c,w.tick)&&
        c.military_service.status==service::Status::active&&
        !c.career_time.retired_since&&portable::ration_ready(c,w.tick)&&
        c.career_time.last_tick<w.tick&&
        c.military_service.last_action<w.tick&&
        c.military_service.exit_checked<w.tick&&c.military_service.offered<w.tick&&
        !(sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y));
}
// Shared preflight for one action or a multi-member atomic transaction.
inline bool prepare(const World& w,const Citizen& c,bool training,
        const founder_policy::Sanctuary* sanctuary,service::Book& result) noexcept {
    if(!project_labor::active||!eligible(w,c,sanctuary))return false;
    const auto slot=live_slot(w,c.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot])return false;
    auto next=c;
    if(!service::credit(next.military_service,w.tick,training,[]() noexcept{return true;})||
       !valid_military_service(next,w.tick))return false;
    result=next.military_service;return true;
}
// Actual portable rations are a mandatory readiness gate. The future
// duty owner must still verify the authority, equipment, actual operation
// and any additional supplies; ordinary survival consumes the carried
// portions, never an additional automatic duty debit.
template<class Commit>
inline bool credit(World& w,Citizen& c,bool training,
        const founder_policy::Sanctuary* sanctuary,const Commit& actual_duty) noexcept {
    static_assert(noexcept(actual_duty()),"military duty owner must not throw");
    service::Book next{};
    if(!prepare(w,c,training,sanctuary,next)||!actual_duty())return false;
    c.military_service=next;
    project_labor::used(w,c.id);
    return true;
}
}
