#pragma once
#include "terrain_probe.hpp"
#include "hydrology.hpp"
namespace genesis::land_water {
// Dimensionless accessible freshwater proxy, NOT a groundwater inventory.
// Moisture estimates local diffuse supply even outside mapped channels.
// A mapped channel contributes additional accessible supply, not fish stock.
// Coefficients are calibration candidates, never guaranteed minimum stocks.
struct Supply {unsigned capacity, recharge_percent;};
inline constexpr Supply supply(unsigned moisture,unsigned runoff) noexcept {
    const unsigned diffuse=25+75*std::min(moisture,255u)/255;
    const unsigned channel=runoff>=hydrology::channel_threshold?25:0;
    return {std::min(100u,50u+diffuse/2+channel),
            diffuse+channel};
}
}
