#pragma once
#include "farm_distribution.hpp"
#include "technology_effects.hpp"
#include "land_movement.hpp"
#include "population.hpp"

namespace genesis::food_barter {
// One local handoff, no currency or independent political sovereignty.
// Food and water are actual Tile stocks, not nutritional equivalence.
// Existing farm batch/reserve and soil moisture threshold are reused.
inline constexpr unsigned version=4,water_target=12;
inline constexpr unsigned pair_count=construction::store_count*(construction::store_count-1)/2;
inline constexpr unsigned pair_index(unsigned a,unsigned b) noexcept {
    if(a>=construction::store_count||b>=construction::store_count||a==b)return pair_count;
    if(a>b){const auto swap=a;a=b;b=swap;}
    return a*(2*construction::store_count-a-1)/2+b-a-1;
}
// Standing mutual consent refers to actual local chairs and physical stores.
// It neither creates stock nor makes an independent military commitment.
struct Authority {
    std::uint64_t source{},destination{},source_chair{},destination_chair{};
    // One-based indices bind the physical store slots and source field.
    unsigned source_slot{},destination_slot{},field_slot{};
};
inline bool valid(const Authority& a) noexcept {
    if(!a.source)return !a.destination&&!a.source_chair&&!a.destination_chair&&
        !a.source_slot&&!a.destination_slot&&!a.field_slot;
    return a.destination&&a.source!=a.destination&&a.source_chair>=3&&
        a.destination_chair>=3&&a.source_chair!=a.destination_chair&&
        a.source_slot&&a.destination_slot&&a.source_slot!=a.destination_slot&&
        a.source_slot<=construction::store_count&&a.destination_slot<=construction::store_count&&
        a.field_slot&&a.field_slot<=construction::field_count;
}
struct Relationship {
    std::uint64_t first{},second{},exchanges{},units{},last_tick{};
    // The last actually accepted reciprocal terms belong to these
    // specific chairs. A successor must consent through a new exchange.
    std::uint64_t first_chair{},second_chair{};
};
struct State {
    std::uint64_t exchanges{},units{},last_tick{};
    std::uint64_t negotiated{},negotiated_units{},last_negotiated{};
    Authority last_authority{};
    std::array<Relationship,pair_count> relations{};
};
struct Receipt {
    std::uint64_t partner{},partner_community{};
    unsigned destination{},food_before{},food_after{},water_before{},water_after{},units{};
    Authority authority{};
};
inline bool valid(const State& s,std::uint64_t tick) noexcept {
    std::uint64_t count=0,units=0,last=0;
    for(const auto& pair:s.relations){
        if(!pair.exchanges){
            if(pair.first||pair.second||pair.units||pair.last_tick||pair.first_chair||pair.second_chair)return false;
            continue;
        }
        if(!pair.first||!pair.second||pair.first==pair.second||!pair.last_tick||
           pair.first_chair<3||pair.second_chair<3||pair.first_chair==pair.second_chair||
           pair.last_tick>tick||pair.exchanges>pair.units||
           (pair.units-1)/farm_distribution::batch>=pair.exchanges||
           pair.exchanges>UINT64_MAX-count||pair.units>UINT64_MAX-units)return false;
        count+=pair.exchanges;units+=pair.units;last=std::max(last,pair.last_tick);
    }
    if(count!=s.negotiated||units!=s.negotiated_units||last!=s.last_negotiated)return false;
    if(s.last_authority.source){
        if(!valid(s.last_authority))return false;
        const auto a=s.last_authority.source_slot-1,b=s.last_authority.destination_slot-1;
        const auto& pair=s.relations[pair_index(a,b)];
        if(pair.last_tick!=s.last_negotiated||
           pair.first!=(a<b?s.last_authority.source:s.last_authority.destination)||
           pair.second!=(a<b?s.last_authority.destination:s.last_authority.source)||
           pair.first_chair!=(a<b?s.last_authority.source_chair:s.last_authority.destination_chair)||
           pair.second_chair!=(a<b?s.last_authority.destination_chair:s.last_authority.source_chair))return false;
    }
    return s.last_tick<=tick&&s.exchanges<=s.last_tick&&bool(s.last_tick)==bool(s.exchanges)&&
        s.exchanges<=s.units&&(!s.units||((s.units-1)/farm_distribution::batch<s.exchanges))&&
        s.negotiated<=s.exchanges&&s.negotiated_units<=s.units&&
        s.negotiated<=s.negotiated_units&&
        (!s.negotiated_units||((s.negotiated_units-1)/farm_distribution::batch<s.negotiated))&&
        bool(s.negotiated)==bool(s.last_negotiated)&&s.last_negotiated<=s.last_tick&&
        bool(s.negotiated)==bool(s.last_authority.source)&&valid(s.last_authority);
}
// A staffed store's standing reciprocal supply policy authorizes this
// handoff. Only the selected logistics worker spends a paid action.
inline Receipt plan(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Citizen& actor,unsigned slot,
        std::uint64_t farmer,std::uint64_t storekeeper,
        const founder_policy::Sanctuary* sanctuary,unsigned store_slot=construction::store,
        const Authority& authority={}) noexcept {
    if(!valid(authority)||actor.id!=farmer||actor.id==storekeeper||!founder_policy::may_work(actor,w.tick)||
       !discovery::available(actor)||slot>=sites.sites.size()||
       store_slot>=sites.sites.size()||construction::kind_at(store_slot)!=construction::store)return {};
    const auto* partner=live_citizen(w,storekeeper);
    const auto& field=sites.sites[slot];const auto& store=sites.sites[store_slot];
    if(!partner||!founder_policy::may_work(*partner,w.tick)||!discovery::available(*partner)||
       partner->career_time.last_tick==w.tick||project_labor::blocked(w,partner->id)||
       discovery::is_researcher(knowledge,partner->id)||
       !discovery::actor_knows(knowledge,*partner,discovery::food_storage)||
       field.stage!=construction::Stage::complete||store.stage!=construction::Stage::complete||
       field.tile>=w.tiles.size()||store.tile>=w.tiles.size()||
       construction::location(actor)!=field.tile||construction::location(*partner)!=store.tile||
       !construction::channel_adjacent(field.tile,store.tile)||
       !land_walkable(w,actor.x,actor.y)||!land_walkable(w,partner->x,partner->y)||
       (sanctuary&&(founder_policy::contains(*sanctuary,actor.x,actor.y)||
                    founder_policy::contains(*sanctuary,partner->x,partner->y)))||
       farm_distribution::destination(w,sites,field.tile)!=int(store.tile))return {};
    const auto a=technology_effects::retained(knowledge,actor,discovery::farming).community;
    const auto b=technology_effects::retained(knowledge,*partner,discovery::food_storage).community;
    if(!a||!b||(!authority.source&&a==b))return {};
    if(authority.source&&(authority.destination!=store.started||
        authority.destination_chair!=partner->id||authority.source_chair==actor.id||
        construction::store_slot(authority.destination_slot-1)!=store_slot||
        construction::field_slot(authority.field_slot-1)!=slot||
        sites.sites[construction::store_slot(authority.source_slot-1)].started!=authority.source))return {};
    const auto& from=w.tiles[field.tile];const auto& to=w.tiles[store.tile];
    if(from.food<=farm_distribution::reserve||from.water>=water_target||
       to.food>=farm_distribution::target||to.water<=farm_distribution::reserve)return {};
    const auto units=std::min({farm_distribution::batch,unsigned(from.food-farm_distribution::reserve),
        unsigned(farm_distribution::target-to.food),unsigned(to.water-farm_distribution::reserve),
        unsigned(water_target-from.water)});
    return {partner->id,b,store.tile,to.food,unsigned(to.food+units),to.water,
            unsigned(to.water-units),units,authority};
}
// Stage both legs using the existing conserved transfer primitive. Publish
// neither if either leg or the lifetime counters cannot be committed.
inline unsigned exchange(World& w,State& state,unsigned source,const Receipt& offer) noexcept {
    if(!valid(offer.authority)||(offer.authority.source&&
       (offer.authority.destination_chair!=offer.partner||state.negotiated==UINT64_MAX||
        offer.units>UINT64_MAX-state.negotiated_units))||
       !offer.units||offer.units>farm_distribution::batch||!w.tick||
       !valid(state,w.tick)||state.last_tick>=w.tick||state.exchanges==UINT64_MAX||
       offer.units>UINT64_MAX-state.units||source>=w.tiles.size()||
       offer.destination>=w.tiles.size()||source==offer.destination||
       !construction::channel_adjacent(source,offer.destination)||
       !farm_distribution::accessible(w,source)||
       !farm_distribution::accessible(w,offer.destination))return 0;
    Relationship* relation=nullptr;
    if(offer.authority.source){
        const auto& auth=offer.authority;
        const auto a=auth.source_slot-1,b=auth.destination_slot-1;
        relation=&state.relations[pair_index(a,b)];
        const auto first=a<b?auth.source:auth.destination;
        const auto second=a<b?auth.destination:auth.source;
        if(relation->exchanges&&(relation->first!=first||relation->second!=second))return 0;
        if(relation->exchanges==UINT64_MAX||offer.units>UINT64_MAX-relation->units)return 0;
    }
    auto& a=w.tiles[source];auto& b=w.tiles[offer.destination];
    if(b.food!=offer.food_before||b.water!=offer.water_before)return 0;
    auto af=a.food,aw=a.water,bf=b.food,bw=b.water;
    const auto food=resource_transfer::move(af,bf,farm_distribution::reserve,
                                           farm_distribution::target,offer.units);
    const auto water=resource_transfer::move(bw,aw,farm_distribution::reserve,water_target,offer.units);
    if(food!=offer.units||water!=offer.units||bf!=offer.food_after||bw!=offer.water_after)return 0;
    a.food=af;a.water=aw;b.food=bf;b.water=bw;
    ++state.exchanges;state.units+=offer.units;state.last_tick=w.tick;
    if(offer.authority.source){
        ++state.negotiated;state.negotiated_units+=offer.units;
        state.last_negotiated=w.tick;state.last_authority=offer.authority;
        const auto& auth=offer.authority;
        const bool forward=auth.source_slot<auth.destination_slot;
        relation->first=forward?auth.source:auth.destination;
        relation->second=forward?auth.destination:auth.source;
        relation->first_chair=forward?auth.source_chair:auth.destination_chair;
        relation->second_chair=forward?auth.destination_chair:auth.source_chair;
        ++relation->exchanges;relation->units+=offer.units;relation->last_tick=w.tick;
    }
    return offer.units;
}
}
