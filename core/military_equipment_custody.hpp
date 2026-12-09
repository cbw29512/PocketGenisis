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
// Shared paid opportunity for automatic local issuance. The same
// custody owner handles all finished asset classes, and no new duty,
// training, service term or inventory is created.
template<class Farms>
inline bool issue_action(Stock& stock,World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& holder,unsigned office,std::uint64_t asset_id,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!project_labor::active||!labor::eligible(w,holder,eden))return false;
    const auto slot=live_slot(w,holder.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot])return false;
    if(!issue(stock,w,knowledge,sites,farms,homes,holder,office,asset_id,eden))return false;
    project_labor::used(w,holder.id);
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
// Reconcile after ordinary and late mortality, before archive retirement.
// Only the current tick's actual death records can release missing holders.
// An item in an inaccessible location is retired rather than teleported.
inline bool reconcile_deaths(Stock& stock,const World& w,
        const founder_policy::Sanctuary* eden) noexcept {
    // Ordinary ticks have no missing holder. Reuse the bounded custody
    // validator and avoid the expensive archive reconciliation path.
    if(valid_custody(stock,w))return true;
    if(!stock.count)return false;
    if(!eden||!founder_policy::valid(*eden)||!valid(stock,w.tick,w.next_citizen_id)||
       w.archive_count>history_capacity)return false;
    auto death=[&](const Asset& a) noexcept -> const DeathRecord* {
        for(std::size_t n=w.archive_count;n>0;--n){
            const auto& d=w.archive[n-1];
            if(d.death_tick!=w.tick)break;
            if(d.citizen.id==a.holder)return &d;
        }
        return nullptr;
    };
    // Preflight every missing holder before any custody mutation.
    for(unsigned i=0;i<stock.count;++i){
        const auto& a=stock.assets[i];
        if(!a.holder)continue;
        for(unsigned j=0;j<i;++j)
            if(stock.assets[j].holder==a.holder&&stock.assets[j].kind==a.kind)return false;
        if(const auto* c=live_citizen(w,a.holder)){
            if(!c->health||c->military_service.status!=service::Status::active||
               c->military_service.organization!=a.organization||
               !valid_military_service(*c,w.tick)||a.assigned<c->military_service.enlisted)
                return false;
            continue;
        }
        const auto* d=death(a);
        if(!d||d->citizen.military_service.status!=service::Status::deceased||
           d->citizen.military_service.organization!=a.organization||
           d->citizen.military_service.ended!=w.tick||
           a.assigned<d->citizen.military_service.enlisted||
           !valid_military_service(d->citizen,w.tick))return false;
    }
    unsigned write=0;
    for(unsigned i=0;i<stock.count;++i){
        auto a=stock.assets[i];
        if(a.holder&&!live_citizen(w,a.holder)){
            const auto& c=death(a)->citizen;
            if(c.x>=width||c.y>=height||!land_walkable(w,c.x,c.y)||
               founder_policy::contains(*eden,c.x,c.y)){
                ++stock.retired;
                if(a.kind==Kind::protective)++stock.retired_protective;
                continue;
            }
            a.tile=static_cast<std::uint16_t>(unsigned(c.y)*width+c.x);
            a.holder=a.assigned=0;
        }
        stock.assets[write++]=a;
    }
    for(unsigned i=write;i<stock.count;++i)stock.assets[i]={};
    stock.count=static_cast<std::uint16_t>(write);
    return valid_custody(stock,w);
}
// Demobilization stages the service mutation before returning every
// physical asset. No time or rations are refunded; normal civilian
// eligibility remains governed by the existing shared labor clock.
inline bool finish_service(Stock& stock,World& w,Citizen& holder,
        const service::Book& next,const founder_policy::Sanctuary* eden) noexcept {
    auto staged=holder;staged.military_service=next;
    if((next.status!=service::Status::demobilized&&next.status!=service::Status::deserted)||
       next.ended!=w.tick||!valid_military_service(staged,w.tick)||
       !return_all(stock,w,holder,eden))return false;
    holder.military_service=next;
    return true;
}
inline bool demobilize(Stock& stock,World& w,Citizen& holder,
        const founder_policy::Sanctuary* eden) noexcept {
    auto next=holder.military_service;
    return service::end(next,w.tick,service::Status::demobilized)&&
        finish_service(stock,w,holder,next,eden);
}
}
