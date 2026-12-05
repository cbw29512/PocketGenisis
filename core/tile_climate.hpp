#pragma once
#include "climate_projection.hpp"
#include "founder_policy.hpp"

namespace genesis::climate {
// One read-only query for both the observer and future survival consumers.
// Eden membership comes exclusively from the canonical sanctuary footprint.
struct TileClimate {
    int temperature{}; // tenths of Celsius
    unsigned season{}; // 0 spring, 1 summer, 2 autumn, 3 winter
    bool sanctuary{};
};
inline TileClimate tile_at_tick(unsigned x,unsigned y,unsigned elevation,
                                std::uint64_t tick,
                                const founder_policy::Sanctuary* garden=nullptr) noexcept {
    if(x>=width||y>=height||elevation>255)return {};
    const bool inside=garden&&founder_policy::contains(*garden,
        static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y));
    return {ambient_at_tick(y,height,elevation,tick,inside),
            inside?0u:local_season(tick,y,height),inside};
}
}
