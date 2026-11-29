#pragma once
#include <algorithm>
#include <cstdint>

namespace genesis::water_budget {
// Integer, single accessible-water store. Inputs/outputs share the existing
// Tile.water unit. This is a conservation kernel, not the complete USGS SWB
// model: soil water, snow, subsurface transport and ocean flux are not stored.
// A caller supplies climate-derived inflow and evaporation demand.
struct Flux {
    unsigned incoming{},stored{},evaporated{},overflow{};
};
inline Flux advance(std::uint16_t& stock,unsigned capacity,unsigned incoming,
                    unsigned evaporation_demand) noexcept {
    // Evaporation can remove only existing water. Apply inflow afterward;
    // above-cap transferred stocks are not silently discarded.
    Flux f{};f.incoming=incoming;
    f.evaporated=std::min(unsigned(stock),evaporation_demand);
    stock-=f.evaporated;
    const auto cap=std::min(capacity,65535u);
    const auto room=cap>stock?cap-stock:0u;
    f.stored=std::min(room,incoming);
    f.overflow=incoming-f.stored;
    stock+=f.stored;
    return f;
}
}
