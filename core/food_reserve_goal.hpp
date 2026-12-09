#pragma once
#include "construction.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "farm_distribution.hpp"
#endif

namespace genesis::storage::goal {
// Experimental reserve coverage: two reference days at three portions
// per nearby resident. Children are conservatively budgeted as adults.
// Only currently reachable consumers count; no global settlement membership
// or future demand is assumed. Physical capacity remains an absolute limit.
inline constexpr unsigned portions_per_day=rules::portions_per_day,coverage_days=rules::coverage_days;
inline constexpr std::uint64_t survey_interval=60;
// Keep uncapped demand distinct from the operational refill target.
// Expansion planning can observe the actual shortfall without granting stock.
inline unsigned required_at(const World& w,const construction::Site& store) noexcept {
    if(store.stage!=construction::Stage::complete||store.tile>=w.tiles.size())return 0;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!farm_distribution::accessible(w,store.tile))return 0;
#endif
    unsigned people=0;
    const auto count=[&](const Citizen& c) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(c.x>=width||c.y>=height||
           !farm_distribution::accessible(w,construction::location(c)))return;
#endif
        if(c.health&&std::abs(int(c.x)-int(store.tile%width))+
                     std::abs(int(c.y)-int(store.tile/width))<=1)++people;
    };
    for(const auto& c:w.founders)count(c);
    for(std::size_t i=0;i<w.descendant_count;++i)count(w.descendants[i]);
    return people*portions_per_day*coverage_days;
}
inline unsigned required(const World& w,const construction::State& sites) noexcept {
    return required_at(w,sites.sites[construction::store]);
}
inline unsigned target(const World& w,const construction::State& sites,
                       unsigned capacity) noexcept {
    return std::min(capacity,required(w,sites));
}
// Hysteresis: replenish below half, stop at target. A single meal or
// spoilage event does not constantly interrupt other productive work.
inline bool refill(bool active,unsigned balance,unsigned desired) noexcept {
    if(!desired||balance>=desired)return false;
    return active||balance<=desired/2;
}
}
