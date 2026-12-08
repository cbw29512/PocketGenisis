#pragma once
#include "world_event_spectrum.hpp"
#include "impact_stock.hpp"
#include "founder_policy.hpp"

namespace genesis::spectrum_impact {
// Bounded existing local stock mechanic, not global catastrophic mortality.
// Retain the old local impact footprint and debit parameters unchanged.
inline constexpr unsigned version=1,radius=2,loss_percent=50;
inline constexpr std::uint64_t domain=UINT64_C(0x53504543494d5043);
constexpr bool admitted(const event_spectrum::Proposal& p) noexcept {
    return p.family==event_spectrum::Family::asteroid&&
           p.severity==event_spectrum::Severity::threat;
}
inline unsigned center(std::uint64_t seed,std::uint64_t year) noexcept {
    Rng root{seed^domain}, draw{root.next()^year};
    std::uint32_t tile{};draw.bounded(width*height,tile);return tile;
}
inline bool apply(World& w,const event_spectrum::Proposal& p,
        const founder_policy::Sanctuary* sanctuary,std::uint64_t& food_total,
        std::uint64_t& wood_total,impact_stock::Loss& loss) noexcept {
    if(!admitted(p)||p.tick!=w.tick||!event_spectrum::same(p,event_spectrum::schedule(w.seed,p.year)))return false;
    const auto outside=[&](std::size_t tile) noexcept {
        return !sanctuary||!founder_policy::contains(*sanctuary,tile%width,tile/width);
    };
    return impact_stock::apply_filtered(w,{center(w.seed,p.year),radius,loss_percent},
                                      food_total,wood_total,loss,outside);
}
}
