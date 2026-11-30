#pragma once
#include "hydrology.hpp"
#include "regional_weather.hpp"

namespace genesis::freshwater::habitat {
// Provisional habitat-support index, NOT physical water volume or discharge.
// Existing runoff is a static catchment potential. Weather modifies the
// habitat index independently of the shared drinking-water inventory.
inline unsigned capacity(const hydrology::Cell& channel,
                         regional_weather::Kind conditions) noexcept {
    if(!hydrology::wet(channel))return 0;
    constexpr unsigned factors[]{100,75,25,120};
    const auto potential=std::min(8u,2u+unsigned(channel.runoff)/4);
    return std::min(8u,potential*factors[unsigned(conditions)]/100);
}
}
