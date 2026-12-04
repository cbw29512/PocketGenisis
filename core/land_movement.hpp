#pragma once
#include "world.hpp"

namespace genesis {
inline bool land_walkable([[maybe_unused]] const World& world,int x,int y) noexcept {
    if(x<0||x>=width||y<0||y>=height)return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(world.surface_rules) {
        if(world.surface_rules!=physical_surface_rules_id)return false;
        const auto& tile=world.tiles[std::size_t(y)*width+std::size_t(x)];
        return tile.surface==Surface::land&&tile.water_body_id==0;
    }
#endif
    return true;
}
// One cardinal step only. Ordinary walking cannot enter or cross a water tile;
// future boat/swim actions will use a separate, fatigue-aware travel contract.
inline bool move_toward(const World& world,Citizen& citizen,int x,int y) noexcept {
    if(!land_walkable(world,citizen.x,citizen.y))return false;
    int next_x=citizen.x,next_y=citizen.y;
    if(citizen.x!=x)next_x+=citizen.x<x?1:-1;
    else if(citizen.y!=y)next_y+=citizen.y<y?1:-1;
    else return false;
    if(!land_walkable(world,next_x,next_y))return false;
    citizen.x=static_cast<std::uint16_t>(next_x);
    citizen.y=static_cast<std::uint16_t>(next_y);
    citizen.action=Action::move;
    return true;
}
}
