#pragma once
#include "construction.hpp"

namespace genesis::storage::goal {
// Experimental reserve coverage: two reference days at three portions
// per nearby resident. Children are conservatively budgeted as adults.
// Only currently reachable consumers count; no global settlement membership
// or future demand is assumed. Physical capacity remains an absolute limit.
inline constexpr unsigned portions_per_day=3,coverage_days=2;
inline constexpr std::uint64_t survey_interval=60;
inline unsigned target(const World& w,const construction::State& sites,
                       unsigned capacity) noexcept {
    const auto& store=sites.sites[construction::store];
    if(store.stage!=construction::Stage::complete||store.tile>=w.tiles.size())return 0;
    unsigned people=0;
    const auto count=[&](const Citizen& c) noexcept {
        if(c.health&&std::abs(int(c.x)-int(store.tile%width))+
                     std::abs(int(c.y)-int(store.tile/width))<=1)++people;
    };
    for(const auto& c:w.founders)count(c);
    for(std::size_t i=0;i<w.descendant_count;++i)count(w.descendants[i]);
    return std::min(capacity,people*portions_per_day*coverage_days);
}
// Hysteresis: replenish below half, stop at target. A single meal or
// spoilage event does not constantly interrupt other productive work.
inline bool refill(bool active,unsigned balance,unsigned desired) noexcept {
    if(!desired||balance>=desired)return false;
    return active||balance<=desired/2;
}
}
