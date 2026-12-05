#pragma once
// Optional disposable combined geography profile. The caller must explicitly
// generate terrain on new-world creation, then retain that same terrain.
#include "terrain_resources.hpp"
#include "regional_weather.hpp"
#ifdef PG_DIFFUSE_LAND_WATER_PROBE
#include "land_water.hpp"
#ifdef PG_LAND_WATER_BUDGET_PROBE
#include "water_budget.hpp"
#endif
#endif
#include "livestock_integration.hpp"
#ifdef PG_GARDEN_SANCTUARY_PROBE
#include "founder_policy.hpp"
#endif

#if defined(PG_WORLD_EVENT_SPECTRUM_PROBE) && !defined(PG_ANNUAL_WORLD_EVENT_PROBE)
#error "Spectrum fixture requires the existing annual world rate contract"
#endif

#if defined(PG_WINTER_FORAGE_PROBE) && defined(PG_LUSH_FOUNDING_PROBE)
#error "Lush rooted browse replaces winter human-edible forage"
#endif

namespace genesis::terrain_renewal {
struct Policy {
    const terrain_probe::State& terrain;
    agriculture::Renewal crops;
    const wildlife::Wildlife& wild;
    const regional_weather::Cache* weather=nullptr;
#ifdef PG_ROOTED_FORAGE_PROBE
    wildlife::Wildlife* forage_state=nullptr;
#endif
#ifdef PG_DIFFUSE_LAND_WATER_PROBE
    const hydrology::State* drainage=nullptr;
#endif
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
    // Explicit disposable fixture input; production never enables this probe.
    const annual_world::Rates* spectrum_rates=nullptr;
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    const founder_policy::Sanctuary* sanctuary=nullptr;
#endif
};
 #ifdef PG_HABITAT_ECOLOGY_PROBE
inline wildlife::TerrainHabitat habitat_for(const Policy& p) noexcept {return {p.terrain};}
#endif
// Distribute fractional renewal over 100 pulses with a stable tile phase.
// No extra RNG, float arithmetic, per-tile timer or second map traversal.
// Over a full 100 pulses at constant season, total potential growth is
// exactly base*percent, before stock caps and land-use suppression.
inline unsigned growth(unsigned base,unsigned percent,std::uint64_t tick,std::size_t i) noexcept {
    const auto phase=static_cast<unsigned>((tick/60%100+i%100)%100);
    const auto rate=base*percent;
    return ((phase+1)*rate)/100-(phase*rate)/100;
}
// Apply the anomaly to growth, not existing inventory. Preserve the
// original arithmetic for normal years and use wide intermediate values.
inline unsigned food_growth(unsigned base,unsigned percent,std::uint64_t tick,
                            std::size_t i,unsigned annual_percent) noexcept {
    if(annual_percent==100)return growth(base,percent,tick,i);
    const auto phase=(tick/60%10000+i%10000)%10000;
    const auto rate=std::uint64_t(base)*percent*annual_percent;
    return static_cast<unsigned>(((phase+1)*rate)/10000-(phase*rate)/10000);
}
inline void renew_tile(Tile& t,Production& p,std::size_t i,std::uint64_t tick,
                       unsigned food,unsigned water,unsigned wood,const Policy& policy) noexcept {
#ifdef PG_GARDEN_SANCTUARY_PROBE
    if(policy.sanctuary&&founder_policy::contains(*policy.sanctuary,
        static_cast<std::uint16_t>(i%width),static_cast<std::uint16_t>(i/width)))return;
#endif
#ifdef PG_PHYSICAL_SURFACE_PROBE
    // Ocean water is saltwater, not a renewable freshwater stock. Terrestrial
    // food and wood also cannot regrow on ocean tiles; marine forage is separate.
    if(t.surface==Surface::ocean) {
        t.food=0;t.wood=0;t.water=0;
        return;
    }
#endif
    const auto& profile=terrain_resources::profiles[static_cast<unsigned>(policy.terrain.cells[i].biome)];
    const auto conditions=policy.weather?
        regional_weather::rates[static_cast<unsigned>(policy.weather->at(tick,i))]:
        regional_weather::rates[0];
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
    const auto annual=policy.spectrum_rates?*policy.spectrum_rates:
        (policy.weather?policy.weather->annual_rates(tick):annual_world::Rates{});
#else
    const auto annual=policy.weather?policy.weather->annual_rates(tick):annual_world::Rates{};
#endif
    const auto annual_percent=annual.food,water_percent=annual.water,wood_percent=annual.wood;
#else
    constexpr unsigned annual_percent=100,water_percent=100,wood_percent=100;
#endif
    // Natural caps constrain new production, never destroy transferred or
    // harvested stock already above a biome's natural carrying capacity.
#ifdef PG_ROOTED_FORAGE_PROBE
    if(policy.forage_state&&policy.crops(i)&&!policy.wild.developed[i]){
        auto& stock=policy.forage_state->tiles[i].forage_stock;
        // Reuse current seasonal and weather-adjusted vegetation production.
        auto amount=food_growth(food,regional_weather::modify(profile.food,conditions.food),tick,i,annual_percent);
#ifdef PG_LUSH_FOUNDING_PROBE
        // Existing winter browse candidate, now applied to rooted plants
        // instead of creating human-edible food. Stock remains exhaustible.
        if(!food){
            using B=terrain_probe::Biome;
            const auto b=policy.terrain.cells[i].biome;
            const unsigned winter=b==B::forest?35:b==B::lowland?20:b==B::grassland?10:0;
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
            // Winter browse retains its ordinary cap and regional weather.
            // Combine independent relative modifiers before rounding output.
            const auto winter_rate=annual_percent+annual.winter_forage>=100?
                annual_percent+annual.winter_forage-100:0u;
#else
            constexpr unsigned winter_rate=100;
#endif
            amount=food_growth(1,regional_weather::modify(winter,conditions.food),tick,i,winter_rate);
        }
#endif
        policy.forage_state->forage_grown+=wildlife::forage::renew(stock,profile.food,amount);
    }
#endif
    if(policy.crops(i)) {
#ifdef PG_WINTER_FORAGE_PROBE
        // Coarse available forage proxy: evergreen browse and dormant
        // plant foods remain available at a low rate in suitable habitats.
        // This is ordinary capped production, not a protected food floor.
        if(!food&&!policy.wild.developed[i]){
            using B=terrain_probe::Biome;
            const auto b=policy.terrain.cells[i].biome;
            const unsigned winter_percent=b==B::forest?35:b==B::lowland?20:b==B::grassland?10:0;
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
            const auto winter_rate=annual_percent+annual.winter_forage>=100?
                annual_percent+annual.winter_forage-100:0u;
#else
            constexpr unsigned winter_rate=100;
#endif
            p.food+=renew_stock(t.food,food_growth(1,regional_weather::modify(winter_percent,conditions.food),tick,i,winter_rate),profile.food);
        }else
#endif
        p.food+=renew_stock(t.food,food_growth(food,regional_weather::modify(profile.food,conditions.food),tick,i,annual_percent),profile.food);
    }
#ifdef PG_DIFFUSE_LAND_WATER_PROBE
    const auto supply=land_water::supply(policy.terrain.cells[i].moisture,
        policy.drainage?policy.drainage->cells[i].runoff:0);
#ifdef PG_LAND_WATER_BUDGET_PROBE
    // Existing weather index is a provisional proxy for dry-air losses,
    // not measured evapotranspiration. The transaction conserves units.
    const auto incoming=food_growth(water,regional_weather::modify(supply.recharge_percent,conditions.water),tick,i,water_percent);
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    const auto evaporation_percent=annual.summer_evaporation!=100&&
        calendar::simulation_season(tick,i/width,height)==1?annual.summer_evaporation:100u;
    const auto evaporate=food_growth(1,100u-std::min(100u,conditions.water),tick,i,evaporation_percent);
#else
    const auto evaporate=growth(1,100u-std::min(100u,conditions.water),tick,i);
#endif
    const auto flux=water_budget::advance(t.water,supply.capacity,incoming,evaporate);
    p.water+=flux.stored;p.water_incoming+=flux.incoming;
    p.water_evaporated+=flux.evaporated;p.water_overflow+=flux.overflow;
#else
    p.water+=renew_stock(t.water,food_growth(water,regional_weather::modify(supply.recharge_percent,conditions.water),tick,i,water_percent),supply.capacity);
#endif
#else
    p.water+=renew_stock(t.water,food_growth(water,regional_weather::modify(profile.water,conditions.water),tick,i,water_percent),profile.water);
#endif
    // Completed developments stop natural wood renewal. Wild habitat
    // restoration is a later explicit land-use/decay transaction.
    if(!policy.wild.developed[i])
        p.wood+=renew_stock(t.wood,food_growth(wood,regional_weather::modify(profile.wood,conditions.wood),tick,i,wood_percent),profile.wood);
    // Stone and geological deposits are finite, never renewed here.
}
}
