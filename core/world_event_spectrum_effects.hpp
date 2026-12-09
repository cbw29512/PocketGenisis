#pragma once
#include "world_event_spectrum.hpp"

namespace genesis::event_spectrum {
// A named face is not proof of a physical event. Only effects with a
// matching existing producer are mapped. Coefficients are provisional;
// reserved proposals must not be reported as successful events.
enum class Effect : std::uint8_t {
    reserved, neutral, winter_forage_down, herd_recruitment_down,
    summer_evaporation_up, winter_forage_up, rain_recharge_up,
    herd_recruitment_up, natural_food_up, summer_evaporation_down,
    forest_growth_up, broad_weather, ecological_opportunity,
    rain_recharge_down, fish_recruitment_down
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,volcanic_production_down, disrupted_seasons, famine_supply_down, ecological_recruitment_down,
    catastrophic_show, drought_growth_down, civilization_disruption, forest_recovery_down
#endif
};
struct Modifier {
    Effect effect{Effect::reserved};
    annual_world::Rates rates{};
    unsigned duration_years{};
};
constexpr Effect effect_for_face(unsigned face) noexcept {
    switch(band(face)){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    case Band::catastrophic:
        // Explicit fictional partial effects. No inferred volcanic
        // eruption, famine deaths, climate temperatures or species loss.
        switch(face){
        case 2:return Effect::volcanic_production_down;
        case 6:return Effect::disrupted_seasons;
        case 7:return Effect::famine_supply_down;
        case 9:return Effect::ecological_recruitment_down;
        case 10:return Effect::civilization_disruption;
        default:return Effect::reserved;
        }
#endif
    case Band::neutral:return Effect::neutral;
    case Band::adverse:{
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Dust-cloud years reuse the legacy drought rate pair, not an
        // invented direct crop loss or an atmospheric dust simulation.
        if((face-11)%15==8)return Effect::drought_growth_down;
        // Partial forest-fire consequence through actual wood renewal.
        if((face-11)%15==7)return Effect::forest_recovery_down;
#endif
        // Explicit catalog slot mapping, not a parser of English titles.
        constexpr Effect slots[]{
            Effect::winter_forage_down,Effect::rain_recharge_down,Effect::reserved,
            Effect::reserved,Effect::reserved,Effect::herd_recruitment_down,
            Effect::fish_recruitment_down,Effect::reserved,Effect::reserved,Effect::reserved,
            Effect::summer_evaporation_up,Effect::reserved,Effect::reserved,
            Effect::reserved,Effect::reserved};
        return slots[(face-11)%15];
    }
    case Band::favorable:{
        constexpr Effect slots[]{
            Effect::winter_forage_up,Effect::rain_recharge_up,
            Effect::herd_recruitment_up,Effect::reserved,Effect::reserved,
            Effect::natural_food_up,Effect::summer_evaporation_down,Effect::reserved,
            Effect::forest_growth_up,Effect::reserved,Effect::reserved,
            Effect::reserved,Effect::reserved,Effect::reserved,Effect::reserved};
        return slots[(face-901)%15];
    }
    case Band::extraordinary:
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Golden Harvest has a partial natural-food renewal effect.
        // Cultivated crop yield has its own paid-work owner.
        if(face==990)return Effect::natural_food_up;
#endif
        return face==993?Effect::broad_weather:
               face==997?Effect::ecological_opportunity:Effect::reserved;
    default:return Effect::reserved;
    }
}
constexpr Modifier modifier(unsigned face) noexcept {
    Modifier m{};m.effect=effect_for_face(face);
    switch(m.effect){
    case Effect::reserved:case Effect::neutral:return m;
    case Effect::winter_forage_down:m.rates.winter_forage=95;break;
    // Dry-well and empty-net proposals only affect the existing recharge
    // and recruitment budgets. No direct well failure or catch penalty.
    case Effect::rain_recharge_down:m.rates.water=95;break;
    case Effect::fish_recruitment_down:m.rates.fish_births=95;break;
    case Effect::herd_recruitment_down:m.rates.livestock_births=95;break;
    case Effect::summer_evaporation_up:m.rates.summer_evaporation=105;break;
    case Effect::winter_forage_up:m.rates.winter_forage=105;break;
    case Effect::rain_recharge_up:m.rates.water=105;break;
    case Effect::herd_recruitment_up:m.rates.livestock_births=105;break;
    case Effect::natural_food_up:m.rates.food=105;break;
    case Effect::summer_evaporation_down:m.rates.summer_evaporation=95;break;
    case Effect::forest_growth_up:m.rates.wood=105;break;
    case Effect::broad_weather:
        m.rates.food=105;m.rates.water=105;m.rates.wood=105;
        m.rates.winter_forage=105;m.rates.summer_evaporation=95;break;
    case Effect::ecological_opportunity:
        m.rates.food=105;m.rates.fish_births=105;m.rates.wild_births=105;break;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Use the existing one-year 95/105 rate vocabulary. Severity is
    // recorded, not converted into an unapproved mortality or multiplier.
    case Effect::catastrophic_show:return m;
    // The council owner, not natural-resource renewal, consumes this
    // one-year window. Do not invent stock or mortality changes.
    case Effect::civilization_disruption:break;
    case Effect::drought_growth_down:m.rates.food=95;m.rates.water=95;break;
    case Effect::forest_recovery_down:m.rates.wood=95;break;
    case Effect::volcanic_production_down:
        m.rates.food=95;m.rates.wood=95;m.rates.winter_forage=95;break;
    case Effect::disrupted_seasons:
        m.rates.food=95;m.rates.water=95;m.rates.wood=95;
        m.rates.winter_forage=95;m.rates.summer_evaporation=105;break;
    case Effect::famine_supply_down:
        m.rates.food=95;m.rates.winter_forage=95;m.rates.livestock_births=95;break;
    case Effect::ecological_recruitment_down:
        m.rates.fish_births=95;m.rates.wild_births=95;m.rates.livestock_births=95;break;
#endif
    }
    m.duration_years=1;return m;
}
// Catalog rates are midpoint inputs. All non-neutral D10 magnitudes
// scale existing signed deviations, not a second random draw.
// Provisional game balance, not measured historical data.
constexpr Modifier modifier(const Proposal& p) noexcept {
    auto m=modifier(p.face);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(p.band==Band::catastrophic&&!unsigned(p.severity))
        return {Effect::catastrophic_show,{},0};
    const auto magnitude=unsigned(p.severity);
    if(conditional_required(p.face)&&magnitude>=1&&magnitude<=10){
        const auto scale=[&](unsigned rate) constexpr noexcept {
            return unsigned(100+(int(rate)-100)*int(magnitude)/5);
        };
        auto& r=m.rates;
        r={scale(r.food),scale(r.water),scale(r.wood),scale(r.fish_births),
           scale(r.wild_births),scale(r.disease_exposure),scale(r.winter_forage),
           scale(r.summer_evaporation),scale(r.livestock_births)};
    }
#endif
    return m;
}
inline annual_world::Rates active_rates(const Proposal& p,std::uint64_t tick) noexcept {
    const auto selected=classify(p.face,p.conditional_face,p.severity_face);
    if(!p.year||!p.tick||annual_world::year_at(p.tick)!=p.year||
       p.band==Band::invalid||selected.band!=p.band||selected.family!=p.family||
       selected.severity!=p.severity||tick<p.tick)return {};
    const auto m=modifier(p);
    return tick-p.tick<std::uint64_t(m.duration_years)*ticks_per_year?
        m.rates:annual_world::Rates{};
}
}
