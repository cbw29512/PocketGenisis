#pragma once
#include "world.hpp"
#include <algorithm>
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "family_rules.hpp"
#endif
#ifdef PG_DAILY_SUBSISTENCE_PROBE
#include "daily_subsistence.hpp"
#endif

namespace genesis::nutrition {
// Provisional dimensionless stock-demand experiment, NOT a human medical
// model. A food/water unit still relieves 12 existing need points. Smaller
// people accumulate fewer points per unit time; thirst is deliberately
// not reduced as far as food. No stored remainder: derive fractional phase
// from persistent world tick and identity. No new RNG or resources.
struct Demand {unsigned food,water;};
inline Demand demand(const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id<=2)return {4,4};
    const auto age=(tick>=c.birth_tick?tick-c.birth_tick:0)/ticks_per_year;
    if(age<2)return {2,3};
    if(age<6)return {2,3};
    if(age<12)return {3,3};
    return {4,4};
}
inline unsigned increment(unsigned quarters,std::uint64_t tick,std::uint64_t id) noexcept {
    #ifdef PG_DAILY_SUBSISTENCE_PROBE
    return daily_subsistence::increment(quarters,tick,id);
    #else
    const unsigned phase=unsigned((tick%4+id%4)%4);
    return ((phase+1)*quarters)/4-(phase*quarters)/4;
    #endif
}
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
inline unsigned conception_odds_multiplier_bps(unsigned condition) noexcept {
    const auto value=std::min(100u,condition);
    return family_rules::nutrition_conception_odds_floor_bps+
        (10000u-family_rules::nutrition_conception_odds_floor_bps)*value/100u;
}
inline unsigned disease_modifier_percent(unsigned condition) noexcept {
    const auto value=std::min(100u,condition);
    return 100u+(family_rules::nutrition_disease_max_percent-100u)*(100u-value)/100u;
}
inline unsigned disease_damage(unsigned base,unsigned condition) noexcept {
    return static_cast<unsigned>((std::uint64_t(base)*disease_modifier_percent(condition)+50u)/100u);
}
inline void update_condition(Citizen& c,std::uint64_t tick) noexcept {
    constexpr auto day_ticks=ticks_per_year/family_rules::nutrition_days_per_year;
    if(!day_ticks||((tick%day_ticks+c.id%day_ticks)%day_ticks))return;
    unsigned loss=0,gain=0;
    if(c.hunger>=family_rules::nutrition_severe_hunger)
        loss=family_rules::nutrition_severe_loss_per_day;
    else if(c.hunger>=family_rules::nutrition_mild_hunger)
        loss=family_rules::nutrition_mild_loss_per_day;
    else if(c.hunger<=family_rules::nutrition_recovery_hunger)
        gain=family_rules::nutrition_recovery_per_day;
    if(loss)c.nutrition_condition=static_cast<std::uint8_t>(
        c.nutrition_condition>loss?c.nutrition_condition-loss:0);
    else if(gain)c.nutrition_condition=static_cast<std::uint8_t>(
        std::min(100u,unsigned(c.nutrition_condition)+gain));
}
#endif
inline void accrue(Citizen& c,std::uint64_t tick) noexcept {
    c.action=Action::idle;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    update_condition(c,tick);
#endif
    const auto rate=demand(c,tick);
    c.hunger=static_cast<std::uint8_t>(std::min(100u,unsigned(c.hunger)+increment(rate.food,tick,c.id)));
    c.thirst=static_cast<std::uint8_t>(std::min(100u,unsigned(c.thirst)+increment(rate.water,tick,c.id)));
}
}
