#pragma once
#include "../core/world.hpp"

namespace genesis::lab {
// Long nature-only diagnostics have no human archive to fill. The human
// cap remains deliberately separate until external history is qualified.
inline constexpr std::uint64_t max_nature_years=100000;
inline constexpr std::uint64_t max_civilization_years=10000;
inline constexpr std::uint64_t default_sample_ticks=3600;
inline constexpr bool horizon_valid(std::uint64_t end,bool nature) noexcept {
    return end>0&&end<=(nature?max_nature_years:max_civilization_years)*ticks_per_year
        &&(!nature||end%60==0);
}
inline constexpr bool sample_valid(std::uint64_t interval) noexcept {
    return interval>0&&interval%60==0&&interval<=max_nature_years*ticks_per_year;
}
static_assert(max_nature_years*ticks_per_year>0xffffffffULL,"exercise 64-bit world time");
static_assert(horizon_valid(4320000000ULL,true),"100000-year nature horizon");
static_assert(!horizon_valid(4320000000ULL,false),"human archive limits remain explicit");
}
