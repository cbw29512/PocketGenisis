#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Local supply transactions require unified lab profile"
#endif
#include "military_authority.hpp"
#include "disease.hpp"
#include "land_movement.hpp"

namespace genesis::military::logistics {
// Controlled local support action. The civilian provider is not assigned
// a new permanent career, and a recipient gains no extra duty action.
template<class Farms>
inline bool supply(World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& provider,Citizen& recipient,unsigned office,bool water,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!project_labor::active||!eden||!founder_policy::valid(*eden)||
       office>=construction::store_count||provider.id<3||recipient.id<3||
       !provider.health||!recipient.health||!valid_diseases(provider)||is_ill(provider)||
       !valid_diseases(recipient)||is_ill(recipient)||
       !founder_policy::may_work(provider,w.tick)||
       !civilian_work_available(provider,w.tick)||!valid_career_time(provider,w.tick)||
       provider.career_time.last_tick>=w.tick||discovery::is_researcher(knowledge,provider.id)||
       !valid_military_service(provider,w.tick)||!valid_military_service(recipient,w.tick)||
       recipient.military_service.status!=service::Status::active||
       recipient.military_service.last_action>=w.tick||
       recipient.military_service.exit_checked>=w.tick||
       recipient.military_service.offered>=w.tick||
       !land_walkable(w,provider.x,provider.y)||!land_walkable(w,recipient.x,recipient.y)||
       founder_policy::contains(*eden,provider.x,provider.y)||
       founder_policy::contains(*eden,recipient.x,recipient.y)||
       provider.hunger>=12||provider.thirst>=12)return false;
    const auto from=live_slot(w,provider.id),to=live_slot(w,recipient.id);
    if(from<2||to<2||from>=live_capacity||to>=live_capacity||from==to||
       project_labor::active->reserved[from]||project_labor::active->used[from]||
       project_labor::active->reserved[to]||project_labor::active->used[to])return false;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    if(!chair||recipient.military_service.organization!=council.store||
       polity::membership(w,sites,farms,homes,provider).polity!=council.store||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))return false;
    if(!portable::handoff(w,recipient,provider,water))return false;
    project_labor::used(w,provider.id);project_labor::used(w,recipient.id);
    return true;
}
}
