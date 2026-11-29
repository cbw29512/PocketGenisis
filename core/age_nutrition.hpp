#pragma once
#include "world.hpp"
#include <algorithm>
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
inline void accrue(Citizen& c,std::uint64_t tick) noexcept {
    c.action=Action::idle;
    const auto rate=demand(c,tick);
    c.hunger=static_cast<std::uint8_t>(std::min(100u,unsigned(c.hunger)+increment(rate.food,tick,c.id)));
    c.thirst=static_cast<std::uint8_t>(std::min(100u,unsigned(c.thirst)+increment(rate.water,tick,c.id)));
}
}
