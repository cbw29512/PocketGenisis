#pragma once
#include <cstdint>

namespace genesis::calendar {
inline constexpr std::uint64_t year_ticks=43200;
inline constexpr unsigned global_season(std::uint64_t tick) noexcept {
    return unsigned((tick%year_ticks)/(year_ticks/4));
}
inline constexpr unsigned local_from_global(unsigned global,unsigned row,
                                             unsigned rows) noexcept {
    return rows>1&&row<rows&&std::uint64_t(row)*2>rows-1?
        (global+2)%4:global;
}
inline constexpr unsigned local_season(std::uint64_t tick,unsigned row,
                                        unsigned rows) noexcept {
    return local_from_global(global_season(tick),row,rows);
}
// Preserve legacy replay. The current full Garden profile uses regional
// seasons for natural renewal, weather, crop work and crop loss.
#ifdef PG_GARDEN_SANCTUARY_PROBE
inline constexpr std::uint16_t simulation_rules_version=2;
#else
inline constexpr std::uint16_t simulation_rules_version=1;
#endif
inline constexpr unsigned simulation_from_global(unsigned global,unsigned row,
                                                   unsigned rows) noexcept {
    return simulation_rules_version==2?local_from_global(global,row,rows):global;
}
inline constexpr unsigned simulation_season(std::uint64_t tick,unsigned row,
                                              unsigned rows) noexcept {
    return simulation_from_global(global_season(tick),row,rows);
}
}
