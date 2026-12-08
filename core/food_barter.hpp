#pragma once
#include "farm_distribution.hpp"
#include "technology_effects.hpp"
#include "land_movement.hpp"
#include "population.hpp"

namespace genesis::food_barter {
// One local handoff, no currency or independent political sovereignty.
// Food and water are actual Tile stocks, not nutritional equivalence.
// Existing farm batch/reserve and soil moisture threshold are reused.
inline constexpr unsigned version=1,water_target=12;
struct State {std::uint64_t exchanges{},units{},last_tick{};};
struct Receipt {
    std::uint64_t partner{},partner_community{};
    unsigned destination{},food_before{},food_after{},water_before{},water_after{},units{};
};
inline bool valid(const State& s,std::uint64_t tick) noexcept {
    return s.last_tick<=tick&&s.exchanges<=s.last_tick&&bool(s.last_tick)==bool(s.exchanges)&&
        s.exchanges<=s.units&&(!s.units||((s.units-1)/farm_distribution::batch<s.exchanges));
}
// A staffed store's standing reciprocal supply policy authorizes this
// handoff. Only the selected logistics worker spends a paid action.
inline Receipt plan(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Citizen& actor,unsigned slot,
        std::uint64_t farmer,std::uint64_t storekeeper,
        const founder_policy::Sanctuary* sanctuary,unsigned store_slot=construction::store) noexcept {
    if(actor.id!=farmer||actor.id==storekeeper||!founder_policy::may_work(actor,w.tick)||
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
    if(!a||!b||a==b)return {};
    const auto& from=w.tiles[field.tile];const auto& to=w.tiles[store.tile];
    if(from.food<=farm_distribution::reserve||from.water>=water_target||
       to.food>=farm_distribution::target||to.water<=farm_distribution::reserve)return {};
    const auto units=std::min({farm_distribution::batch,unsigned(from.food-farm_distribution::reserve),
        unsigned(farm_distribution::target-to.food),unsigned(to.water-farm_distribution::reserve),
        unsigned(water_target-from.water)});
    return {partner->id,b,store.tile,to.food,unsigned(to.food+units),to.water,
            unsigned(to.water-units),units};
}
// Stage both legs using the existing conserved transfer primitive. Publish
// neither if either leg or the lifetime counters cannot be committed.
inline unsigned exchange(World& w,State& state,unsigned source,const Receipt& offer) noexcept {
    if(!offer.units||offer.units>farm_distribution::batch||!w.tick||
       !valid(state,w.tick)||state.last_tick>=w.tick||state.exchanges==UINT64_MAX||
       offer.units>UINT64_MAX-state.units||source>=w.tiles.size()||
       offer.destination>=w.tiles.size()||source==offer.destination||
       !construction::channel_adjacent(source,offer.destination)||
       !farm_distribution::accessible(w,source)||
       !farm_distribution::accessible(w,offer.destination))return 0;
    auto& a=w.tiles[source];auto& b=w.tiles[offer.destination];
    if(b.food!=offer.food_before||b.water!=offer.water_before)return 0;
    auto af=a.food,aw=a.water,bf=b.food,bw=b.water;
    const auto food=resource_transfer::move(af,bf,farm_distribution::reserve,
                                           farm_distribution::target,offer.units);
    const auto water=resource_transfer::move(bw,aw,farm_distribution::reserve,water_target,offer.units);
    if(food!=offer.units||water!=offer.units||bf!=offer.food_after||bw!=offer.water_after)return 0;
    a.food=af;a.water=aw;b.food=bf;b.water=bw;
    ++state.exchanges;state.units+=offer.units;state.last_tick=w.tick;return offer.units;
}
}
