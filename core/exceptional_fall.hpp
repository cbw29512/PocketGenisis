#pragma once
#include "world.hpp"
#include "impact_stock.hpp"
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#include "annual_world_policy.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "spectrum_impact.hpp"
#endif
#endif
#include <algorithm>
#include <cstdlib>

namespace genesis::exceptional {
// Isolated first candidate: local fall and stock damage, not an impact
// physics or extinction model. Annual world-wide opportunities, not per Pixel.
enum class Kind : std::uint8_t { none, fragment, damaging_fall
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,spectrum_stock_impact
#endif
};
struct Event {
    Kind kind{};
    std::uint64_t tick{};
    std::uint16_t tile{}, delivered{};
    std::uint64_t food_lost{},wood_lost{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    spectrum_impact::Evidence impact{};
#endif
};
struct State {
    // Separate finite surface material: never overwrite an existing ore seam.
    std::array<std::uint32_t,std::size_t(width)*height> meteoritic_iron{};
    std::uint64_t evaluated_year{},events{},delivered{},food_lost{},wood_lost{};
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    annual_world::Event scheduled{};
#endif
};
// Provisional fictional frequency: exactly 1/1000 combined per annual
// opportunity, one twentieth of those damaging. Not Earth-calibrated.
inline Event propose(std::uint64_t seed,std::uint64_t year) noexcept {
    if(!year||year>std::numeric_limits<std::uint64_t>::max()/ticks_per_year)return {};
    Rng rng{seed^UINT64_C(0x4d4554454f523031)};
    Rng opportunity{rng.next()^year};
    std::uint32_t roll{},tile{},units{};
    opportunity.bounded(20000,roll);
    if(roll>=20)return {};
    opportunity.bounded(width*height,tile);
    opportunity.bounded(8,units);
    return {roll==0?Kind::damaging_fall:Kind::fragment,year*ticks_per_year,
            static_cast<std::uint16_t>(tile),static_cast<std::uint16_t>(units+1),0,0};
}
inline bool valid(const State& state,std::uint64_t tick) noexcept {
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    const auto year=annual_world::year_at(tick);
    if(year&&(!annual_world::valid(state.scheduled)||state.scheduled.year!=year))return false;
    if(!year&&state.scheduled.year)return false;
    const auto expected=year?year-unsigned(tick<state.scheduled.tick):0;
#else
    const auto expected=tick/ticks_per_year;
#endif
    if(state.evaluated_year!=expected||state.events>state.evaluated_year)return false;
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
    if(state.delivered<state.events||(state.delivered/8>state.events||
        (state.delivered/8==state.events&&state.delivered%8)))return false;
#endif
    std::uint64_t total=0;
    for(auto amount:state.meteoritic_iron)total+=amount;
    // No extraction yet. Require complete conservation of externally delivered stock.
    if(total!=state.delivered)return false;
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
    // Face 1000 is a reserved discovery proposal, never a legacy meteor.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(state.delivered||(!state.events&&(state.food_lost||state.wood_lost)))return false;
#else
    if(state.events||state.delivered||state.food_lost||state.wood_lost)return false;
#endif
#endif
    return true;
}
// Boundary validation for versioned persistence: a structurally legal
// schedule from another seed, or an altered roll/date, is not this world.
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
inline bool valid_for_seed(const State& state,std::uint64_t seed,std::uint64_t tick) noexcept {
    return valid(state,tick)&&annual_world::matches_seed(state.scheduled,seed,tick);
}
#endif
inline bool advance(World& world,State& state,Event& event
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,const founder_policy::Sanctuary* sanctuary=nullptr
#endif
        ) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Observation is scratch, not saved state. Clear its visible prefix,
    // not thousands of unused map receipts, on each ordinary tick.
    event.kind=Kind::none;event.tick=0;event.tile=0;event.delivered=0;
    event.food_lost=event.wood_lost=0;event.impact.size=0;
#else
    event={};
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    const auto year=annual_world::year_at(world.tick);
    if(year==state.evaluated_year)return true;
    if(year!=state.evaluated_year+1)return false;
    if(state.scheduled.year!=year)state.scheduled=annual_world::schedule(world.seed,year);
    if(!annual_world::valid(state.scheduled))return false;
    if(world.tick<state.scheduled.tick)return true;
    // Verify the deterministic schedule at execution before changing any
    // stock. This costs a single isolated recomputation per evaluated year,
    // not one additional gameplay draw or a per-tile operation.
    if(world.tick!=state.scheduled.tick||
       !annual_world::matches_seed(state.scheduled,world.seed,world.tick))return false;
    const auto& selected=state.scheduled;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto proposal=event_spectrum::schedule(world.seed,year);
    if(spectrum_impact::admitted(proposal)){
        impact_stock::Loss loss{};
        if(state.events==UINT64_MAX||!spectrum_impact::apply(world,proposal,sanctuary,
                state.food_lost,state.wood_lost,loss,event.impact))return false;
        ++state.events;state.evaluated_year=year;
        event.kind=Kind::spectrum_stock_impact;event.tick=world.tick;
        event.tile=static_cast<std::uint16_t>(spectrum_impact::center(world.seed,year));
        event.food_lost=loss.food;event.wood_lost=loss.wood;
        return true;
    }
#endif
    Event candidate{};
    if(annual_policy::legacy_meteor_enabled&&
       (selected.kind==annual_world::Kind::fragment||selected.kind==annual_world::Kind::damaging_fall))
        candidate={selected.kind==annual_world::Kind::fragment?Kind::fragment:Kind::damaging_fall,
                   selected.tick,selected.tile,selected.units,0,0};
#else
    const auto year=world.tick/ticks_per_year;
    if(year==state.evaluated_year)return true;
    if(year!=state.evaluated_year+1||world.tick%ticks_per_year)return false;
    auto candidate=propose(world.seed,year);
#endif
    if(candidate.kind==Kind::none){state.evaluated_year=year;return true;}
    auto& material=state.meteoritic_iron[candidate.tile];
    if(material>std::numeric_limits<std::uint32_t>::max()-candidate.delivered||
       state.delivered>std::numeric_limits<std::uint64_t>::max()-candidate.delivered)return false;
    // The current candidate damages only standing food and wood stocks.
    // No implicit casualty, crater, climate, wildlife or building simulation.
    if(candidate.kind==Kind::damaging_fall){
        impact_stock::Loss loss{};
        if(!impact_stock::apply(world,{candidate.tile,2,50},state.food_lost,state.wood_lost,loss))return false;
        candidate.food_lost=loss.food;candidate.wood_lost=loss.wood;
    }
    material+=candidate.delivered;state.delivered+=candidate.delivered;
    ++state.events;state.evaluated_year=year;
    event=candidate;return true;
}
}
