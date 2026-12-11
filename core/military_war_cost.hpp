#pragma once
#include "military_war_outcomes.hpp"

namespace genesis::military::war {
// Existing practice wear unit, provisionally applied to actual war duty.
// Keep the last unit for the canonical replacement or exit owner.
inline constexpr unsigned condition_cost=1;
inline bool charge(World& w,Citizen& c,equipment::Book& stock,const Row& row,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto& m=row.member;
    if(!portable::ration_ready(c,w.tick)||
       m.pixel!=c.id||m.term!=c.military_service.terms||
       m.organization!=c.military_service.organization||
       m.asset!=service::current_asset(c.military_service)||
       m.health!=c.health||m.food!=c.carried.food||m.water!=c.carried.water||
       m.food_until!=c.carried.food_until||m.water_source!=c.carried.water_source_plus_one||
       m.water_burden!=c.carried.water_source_burden||!labor::eligible(w,c,sanctuary)||
       !admission::valid_custody(w,stock))return false;
    auto* asset=equipment::find(stock,m.asset);
    if(!asset||asset->condition!=m.condition||asset->holder!=c.id||
       asset->condition<=condition_cost||asset->changed_tick>=w.tick||
       c.military_service.duty!=row.duty_before||
       row.duty_before==UINT64_MAX||row.duty_after!=row.duty_before+1||
       row.condition_after!=m.condition-condition_cost)return false;
    auto next=c;
    if(!service::credit(next.military_service,w.tick,false,[]() noexcept{return true;})||
       !valid_military_service(next,w.tick)||
       next.military_service.duty!=row.duty_after)return false;
    // Late strategic phase: ordinary work allocation has already ended.
    if(!equipment::wear(stock,w,m.asset,c,condition_cost))return false;
    c.military_service=next.military_service;
    return true;
}
}
