#pragma once
#include "world.hpp"

namespace genesis {
// Shared physical source predicate: direct drinks and carried collection.
inline bool drinkable_water_location([[maybe_unused]] const World& w,int x,int y) noexcept {
    if(x<0||x>=width||y<0||y>=height)return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules) {
        if(w.surface_rules!=physical_surface_rules_id)return false;
        const auto& tile=w.tiles[static_cast<std::size_t>(y)*width+static_cast<std::size_t>(x)];
        // A Pixel must stand on land. Raw river/lake and ocean tiles are
        // not drinking locations; surface water needs a qualified potable path.
        return tile.surface==Surface::land&&tile.water_body_id==0;
    }
#endif
    return true;
}
}
