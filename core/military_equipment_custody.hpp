#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Equipment custody belongs to the unified lab profile"
#endif
#include "military_equipment_stock.hpp"
#include "military_authority.hpp"
#include "military_labor.hpp"

namespace genesis::military::equipment {
// A handover is local and exclusive. Authorization alone cannot create
// equipment, teleport it, issue it twice, or establish a service record.
template<class Farms>
inline bool issue(Stock& stock,const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const Citizen& holder,unsigned office,std::uint64_t asset_id,
        const founder_policy::Sanctuary* eden) noexcept {
    if(office>=construction::store_count||!eden||!founder_policy::valid(*eden)||
       !valid_custody(stock,w)||live_citizen(w,holder.id)!=&holder||
       !holder.health||holder.x>=width||holder.y>=height||
       founder_policy::contains(*eden,holder.x,holder.y)||
       !land_walkable(w,holder.x,holder.y)||
       !valid_military_service(holder,w.tick)||
       holder.military_service.status!=service::Status::active)return false;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    auto* a=find(stock,asset_id);
    if(!chair||!a||a->holder||a->organization!=council.store||
       holder.military_service.organization!=council.store||
       a->tile!=unsigned(holder.y)*width+holder.x||
       has_kind(stock,holder.id,a->kind)||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))return false;
    a->holder=holder.id;a->assigned=w.tick;
    return true;
}
// Physical release uses the actual holder's position. An absent or dead
// person is not silently replaced by an arbitrary custodian. Death salvage
// requires a separate archive-aware transaction.
inline bool return_all(Stock& stock,const World& w,const Citizen& holder,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||!valid_custody(stock,w)||
       live_citizen(w,holder.id)!=&holder||!holder.health||
       holder.military_service.status!=service::Status::active||
       holder.x>=width||holder.y>=height||!land_walkable(w,holder.x,holder.y)||
       founder_policy::contains(*eden,holder.x,holder.y))return false;
    for(unsigned i=0;i<stock.count;++i){
        auto& a=stock.assets[i];
        if(a.holder!=holder.id)continue;
        a.tile=static_cast<std::uint16_t>(unsigned(holder.y)*width+holder.x);
        a.holder=a.assigned=0;
    }
    return true;
}
// Demobilization stages the service mutation before returning every
// physical asset. No time or rations are refunded; normal civilian
// eligibility remains governed by the existing shared labor clock.
inline bool demobilize(Stock& stock,World& w,Citizen& holder,
        const founder_policy::Sanctuary* eden) noexcept {
    auto staged=holder;
    if(!service::end(staged.military_service,w.tick,service::Status::demobilized)||
       !valid_military_service(staged,w.tick)||!return_all(stock,w,holder,eden))return false;
    holder.military_service=staged.military_service;
    return true;
}
}
