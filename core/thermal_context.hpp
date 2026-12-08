#pragma once
#if !defined(PG_GARDEN_SANCTUARY_PROBE) || !defined(PG_AGE_NUTRITION_PROBE) || !defined(PG_DAILY_SUBSISTENCE_PROBE)
#error "Thermal experiment requires the full Garden daily subsistence profile"
#endif
#include "thermal_policy.hpp"
#include "tile_climate.hpp"
#include "terrain_probe.hpp"
#include "regional_weather.hpp"
#include "age_nutrition.hpp"
#include <algorithm>
#include <cstddef>

namespace genesis::thermal {
// Borrow canonical terrain, weather and Eden for the current world step.
// Never serialize this context or retain it in a Citizen.
// Immutable start-of-tick snapshot. A bed claim alone is not protection.
struct ShelterSample {
    std::uint64_t id{};
    std::uint16_t tile{};
    unsigned condition{};
};
struct ShelterView {
    const ShelterSample* records{};
    std::size_t count{};
    unsigned condition_at(const Citizen& c,std::size_t tile) const noexcept {
        if(!records||!count)return 0;
        const auto* end=records+count;
        const auto* at=std::lower_bound(records,end,c.id,
            [](const ShelterSample& sample,std::uint64_t id){return sample.id<id;});
        return at!=end&&at->id==c.id&&at->tile==tile?at->condition:0;
    }
};
struct Context {
    const terrain_probe::State& terrain;
    const regional_weather::Cache& weather;
    const founder_policy::Sanctuary& sanctuary;
    ShelterView shelters{};
};
struct Scope {
    World& world;
    const Context* previous;
    Scope(World& w,const Context& context) noexcept
        :world(w),previous(w.thermal_context){world.thermal_context=&context;}
    ~Scope(){world.thermal_context=previous;}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
};
inline Stress at(const World& w,const Citizen& c) noexcept {
    if(!w.thermal_context||c.x>=width||c.y>=height)return {};
    const auto& context=*w.thermal_context;
    const auto tile=std::size_t(c.y)*width+c.x;
    const auto climate=climate::tile_at_tick(c.x,c.y,context.terrain.cells[tile].elevation,
                                             w.tick,&context.sanctuary);
    if(climate.sanctuary)return {};
    const auto stress=evaluate({climate.temperature,
                     context.weather.at(w.tick,tile)==regional_weather::Kind::rain,false});
    if(!stress.cold&&!stress.heat)return stress;
    auto result=sheltered(stress,context.shelters.condition_at(c,tile));
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Wear insulation only when cold. Multiply remaining exposure; do not
    // add shelter and clothing relief or grant direct health restoration.
    const auto condition=clothing::condition(c.garment,w.tick,ticks_per_year);
    result.cold=result.cold*(10000-condition*clothing::cold_relief)/10000;
#endif
    return result;
}
inline void accrue_needs(const World& w,Citizen& c) noexcept {
    const auto stress=at(w,c);
    if(!stress.cold&&!stress.heat)return;
    const auto demand=nutrition::demand(c,w.tick);
    constexpr auto period=static_cast<unsigned>(daily_subsistence::period);
    const auto food=extra_annual(daily_subsistence::annual_adult_points*demand.food,
                                 stress.cold,max_extra_food_percent);
    const auto water=extra_annual(daily_subsistence::annual_adult_points*demand.water,
                                  stress.heat,max_extra_water_percent);
    c.hunger=static_cast<std::uint8_t>(std::min(100u,unsigned(c.hunger)+
                 pulse(food,period,w.tick,c.id)));
    c.thirst=static_cast<std::uint8_t>(std::min(100u,unsigned(c.thirst)+
                 pulse(water,period,w.tick,c.id)));
}
#ifdef PG_FATIGUE_PROBE
inline void accrue_fatigue(const World& w,Citizen& c) noexcept {
    c.fatigue=static_cast<std::uint8_t>(std::min(100u,unsigned(c.fatigue)+
                 fatigue_pulse(at(w,c),w.tick,c.id)));
    // Same existing threshold, no extra action or direct health damage.
    if(c.fatigue>=72)c.rest_intent=1;
}
#endif
}
