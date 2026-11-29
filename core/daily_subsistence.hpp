#pragma once
#include "world.hpp"
#include <algorithm>

namespace genesis::daily_subsistence {
// Lab-only rational demand: three paid portions/day on a 365-day reference
// year. This does not define physical energy or water units for other stocks.
inline constexpr unsigned reference_days=365,adult_portions=3,points_per_portion=12;
inline constexpr std::uint64_t period=4*ticks_per_year;
inline constexpr unsigned annual_adult_points=reference_days*adult_portions*points_per_portion;
static_assert(annual_adult_points*4<period,"at most one need point per tick");
inline unsigned increment(unsigned age_quarters,std::uint64_t tick,std::uint64_t id) noexcept {
    // Stable stagger; reduce both operands before adding to avoid overflow.
    const auto phase=(tick%period+id%period)%period;
    const auto rate=std::uint64_t(annual_adult_points)*std::min(4u,age_quarters);
    return unsigned((phase+1)*rate/period-phase*rate/period);
}
}
