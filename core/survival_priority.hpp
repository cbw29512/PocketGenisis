#pragma once
#include "world.hpp"

namespace genesis::priority {
// A transient assessment, not another persisted needs meter. Physical
// hazards must come from qualified environmental systems, never tile names.
enum class Need : std::uint8_t { none, air_safety, exposure, water, food };
struct Assessment {
    bool immediate_danger{},dangerous_exposure{},urgent_water{},urgent_food{};
};
inline constexpr Need primary(Assessment a) noexcept {
    if(a.immediate_danger)return Need::air_safety;
    if(a.dangerous_exposure)return Need::exposure;
    if(a.urgent_water)return Need::water;
    if(a.urgent_food)return Need::food;
    return Need::none;
}
inline constexpr bool water_first(const Citizen& c) noexcept {
#ifdef PG_SURVIVAL_PRIORITY_PROBE
    const auto need=primary({false,false,c.thirst>=12,c.hunger>=12});
    if(need!=Need::none)return need==Need::water;
#endif
    // Preserve legacy choice outside urgent survival and in controls.
    return c.thirst>=c.hunger;
}
}
