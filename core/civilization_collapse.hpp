#pragma once
#include "world_event_spectrum_cache.hpp"
#include "spectrum_impact.hpp"

namespace genesis::civilization_collapse {
// Temporary loss of institutional authority, not a new government,
// erased history, destroyed buildings, forced migration or invented war.
inline constexpr unsigned version=1;
constexpr bool admitted(const event_spectrum::Proposal& p) noexcept {
    return p.family==event_spectrum::Family::civilization&&
           p.band==event_spectrum::Band::catastrophic&&p.conditional_face==10&&
           unsigned(p.severity)>=1&&unsigned(p.severity)<=10;
}
inline bool affects(const event_spectrum::Proposal& p,std::uint64_t seed,
                    std::uint64_t tick,unsigned tile) noexcept {
    if(!admitted(p)||!p.tick||tick<p.tick||
       tick-p.tick>=ticks_per_year||tile>=std::size_t(width)*height)return false;
    const auto level=unsigned(p.severity);
    if(level==10)return true;
    // Reuse the existing physical center and radius-two unit. Each
    // lower D10 enlarges the Manhattan footprint; ten is global.
    const auto center=spectrum_impact::center(seed,p.year);
    const auto distance=unsigned(std::abs(int(tile%width)-int(center%width))+
                                 std::abs(int(tile/width)-int(center/width)));
    return distance<=spectrum_impact::radius*level;
}
inline bool blocked(const World& w,unsigned tile) noexcept {
    // Derived cache only, keyed by world seed and calendar. No checkpoint
    // field or per-Pixel timer. Reuse the shared annual window calculator.
    static thread_local event_spectrum::RateCache cache{};
    cache.at(w.seed,w.tick);
    for(const auto& p:cache.events)
        if(affects(p,w.seed,w.tick,tile))return true;
    return false;
}
}
