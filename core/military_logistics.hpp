#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Local supply transactions require unified lab profile"
#endif
#include "military_equipment_custody.hpp"
#include "disease.hpp"
#include "land_movement.hpp"
#include "resource_search.hpp"

namespace genesis::military::logistics {
// One common admission gate for local delivery and its preceding
// ordinary movement. No durable job or second population owner.
template<class Farms>
inline bool eligible(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& provider,Citizen& recipient,unsigned office,bool water,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!project_labor::active||!eden||!founder_policy::valid(*eden)||
       provider.action!=Action::idle||recipient.action!=Action::idle||
       !portable::valid(provider)||!portable::valid(recipient)||
#ifdef PG_FATIGUE_PROBE
       provider.rest_intent||
#endif
       (water?(!provider.carried.water||recipient.carried.water):
           (!provider.carried.food||provider.carried.food_until<=w.tick||
            recipient.carried.food>=portable::food_capacity(recipient,w.tick)||
            (recipient.carried.food&&recipient.carried.food_until<=w.tick)))||
       office>=construction::store_count||provider.id<3||recipient.id<3||
       !provider.health||!recipient.health||!valid_diseases(provider)||is_ill(provider)||
       !valid_diseases(recipient)||is_ill(recipient)||
       !founder_policy::may_work(provider,w.tick)||
       !civilian_work_available(provider,w.tick)||!valid_career_time(provider,w.tick)||
       provider.career_time.last_tick>=w.tick||discovery::is_researcher(knowledge,provider.id)||
       !valid_military_service(provider,w.tick)||!valid_military_service(recipient,w.tick)||
       recipient.military_service.status!=service::Status::active||
       !valid_career_time(recipient,w.tick)||recipient.career_time.last_tick>=w.tick||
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
    return true;
}
template<class Farms>
inline bool supply(World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& provider,Citizen& recipient,unsigned office,bool water,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!eligible(w,knowledge,sites,farms,homes,provider,recipient,office,water,eden)||
       !portable::handoff(w,recipient,provider,water))return false;
    project_labor::used(w,provider.id);project_labor::used(w,recipient.id);
    return true;
}
// Local civilian support travel is a normal one-tile movement action.
// No remote transfer, new rations, combat duty, or special terrain rules.
template<class Farms>
inline bool approach(World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& provider,Citizen& recipient,unsigned office,bool water,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!eligible(w,knowledge,sites,farms,homes,provider,recipient,office,water,eden))return false;
    const auto& council=food_council::at(farms,office);
    if(provider.id==council.chair||provider.career_time.occupation||
       polity::membership(w,sites,farms,homes,provider).source!=polity::Source::residence)return false;
    const auto distance=std::abs(int(provider.x)-int(recipient.x))+
                        std::abs(int(provider.y)-int(recipient.y));
    if(!distance||distance>awareness_radius(provider,w.tick))return false;
    // Existing pathfinding chooses the next legal step and enforces Eden.
    // Both endpoints were checked above; borrowing the sanctuary also
    // makes direct controlled invocations obey the same path boundary.
    const SanctuaryMovementScope boundary{w,eden};
    if(!move_toward(w,provider,recipient.x,recipient.y))return false;
    project_labor::used(w,provider.id);
    return true;
}
// Use the existing project scope after ordinary economic work and before
// late mortality. No search or allocation in worlds without actual stock.
// Only actual service members holding an issued asset can request aid.
// Optional approach spends a real movement action, never a delivery.
template<class Farms>
inline unsigned schedule(const equipment::Stock& stock,World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,
        const founder_policy::Sanctuary* eden,bool allow_travel=false,
        unsigned* traveled=nullptr) noexcept {
    if(!stock.count||stock.count>equipment::capacity||!project_labor::active||
       !eden||!founder_policy::valid(*eden))return 0;
    // Census is derived from housing and staffed workplaces, not a full
    // map search per citizen. Recheck live IDs and claims after each action.
    const auto residents=polity::census(w,sites,farms,homes);
    unsigned delivered=0;
    for(unsigned i=0;i<stock.count;++i){
        const auto& asset=stock.assets[i];
        if(!asset.holder||asset.kind!=equipment::Kind::primitive)continue;
        const auto slot=live_slot(w,asset.holder);
        if(slot<2||slot>=live_capacity||project_labor::active->used[slot]||
           project_labor::active->reserved[slot])continue;
        auto& recipient=w.descendants[slot-2];
        if(!recipient.health||recipient.action!=Action::idle||
           recipient.military_service.status!=service::Status::active||
           recipient.military_service.organization!=asset.organization||
           !portable::valid(recipient)||portable::ration_ready(recipient,w.tick))continue;
        // Ordinary survival takes precedence; a missing portion does not
        // justify bypassing the need-relief owner or accepting spoiled food.
        const bool water=!recipient.carried.water;
        if(!water&&(recipient.carried.food||recipient.carried.food_until))continue;
        unsigned office=construction::store_count;
        for(unsigned j=0;j<construction::store_count;++j)
            if(food_council::at(farms,j).store==asset.organization){office=j;break;}
        if(office==construction::store_count)continue;
        const auto& council=food_council::at(farms,office);
        // The existing sorted census supplies stable donor order. Preserve
        // standing civilian appointments; no forced work or replacement.
        bool assigned=false;
        // Always prefer an actual local delivery before asking a donor
        // to walk. Stable census order resolves equal opportunities.
        for(unsigned pass=0;pass<(allow_travel?2u:1u)&&!assigned;++pass)
        for(const auto& member:residents){
            if(!member.id||member.id==recipient.id||member.id==council.chair||
               member.affiliation.polity!=asset.organization||
               member.affiliation.source!=polity::Source::residence)continue;
            const auto from=live_slot(w,member.id);
            if(from<2||from>=live_capacity)continue;
            auto& provider=w.descendants[from-2];
            if(provider.career_time.occupation||provider.action!=Action::idle)continue;
            const bool local=provider.x==recipient.x&&provider.y==recipient.y;
            if(!pass&&local&&supply(w,knowledge,sites,farms,homes,provider,recipient,office,water,eden)){
                ++delivered;assigned=true;break;
            }
            if(pass&&!local&&approach(w,knowledge,sites,farms,homes,provider,recipient,office,water,eden)){
                if(traveled)++*traveled;
                // Only the donor spends this action. The recipient
                // retains ordinary survival and other eligible actions.
                assigned=true;break;
            }
        }
    }
    return delivered;
}
}
