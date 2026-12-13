#pragma once
#include "resource_search.hpp"

namespace genesis::resource_memory {
// Remember only sources encountered on the current tile. No global stock
// lookup, map-sharing, inheritance or supernatural knowledge.
inline void observe(const World& w,Citizen& c) noexcept {
    const auto tile=std::size_t(c.y)*width+c.x;
    if(tile>=w.tiles.size())return;
    const auto key=static_cast<std::uint16_t>(tile+1);
    const auto& stock=w.tiles[tile];
    auto update=[&](std::uint16_t& remembered,unsigned amount){
        if(amount>=12)remembered=key;
        else if(!amount&&remembered==key)remembered=0;
    };
    update(c.remembered.food,stock.food);
    update(c.remembered.water,stock.water);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(c.remembered.prey&&(c.remembered.prey==key||w.tick>=c.remembered.prey_until)){
        c.remembered.prey=0;c.remembered.prey_until=0;
    }
#endif
}
inline ResourceTarget recall(const Citizen& c,bool water) noexcept {
    const auto key=water?c.remembered.water:c.remembered.food;
    if(!key||key>std::size_t(width)*height)return {};
    const auto tile=key-1;
    const int x=tile%width,y=tile/width;
    if(x==c.x&&y==c.y)return {};
    return {x,y,true};
}
// Prepare a journey only when a nearby resource is running low and the
// associated need has begun to rise. No extra consumption or movement.
// Other urgent needs, caregiving, fatigue and reserved work take priority.
inline ResourceTarget prepare(const World& w,const Citizen& c) noexcept {
    const auto& tile=w.tiles[std::size_t(c.y)*width+c.x];
    const bool water=c.thirst>=6&&tile.water<2;
    const bool food=c.hunger>=6&&tile.food<2;
    if(!water&&!food)return {};
#ifdef PG_SURVIVAL_PRIORITY_PROBE
    const bool first_water=water;
#else
    const bool first_water=water&&(!food||c.thirst>=c.hunger);
#endif
    auto target=recall(c,first_water);
    if(target.found)return target;
    if(water&&food)return recall(c,!first_water);
    return {};
}
}
