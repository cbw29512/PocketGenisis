#pragma once
#include "world_event_spectrum.hpp"
#include "impact_stock.hpp"
#include "founder_policy.hpp"

namespace genesis::spectrum_impact {
// Bounded existing local stock mechanic, not global catastrophic mortality.
// Retain the old local impact footprint and debit parameters unchanged.
inline constexpr unsigned version=4,radius=2,loss_percent=50;
inline constexpr unsigned footprint_capacity=1+2*radius*(radius+1);
struct TileDebit {
    unsigned tile{},food_before{},food_after{},wood_before{},wood_after{};
    bool protected_tile{};
};
struct Evidence {
    std::array<TileDebit,footprint_capacity> rows{};
    unsigned size{};
};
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
        std::uint64_t& wood_total,impact_stock::Loss& loss,Evidence& evidence) noexcept {
    evidence={};
    if(!admitted(p)||p.tick!=w.tick||!event_spectrum::same(p,event_spectrum::schedule(w.seed,p.year)))return false;
    const auto outside=[&](std::size_t tile) noexcept {
        return !sanctuary||!founder_policy::contains(*sanctuary,tile%width,tile/width);
    };
    const impact_stock::Footprint footprint{center(w.seed,p.year),radius,loss_percent};
    // Snapshot only this bounded footprint. Actual debit is still owned
    // by the shared transaction; no second stock mutation or inferred loss.
    Evidence staged{};
    impact_stock::each(footprint,[&](std::size_t tile) noexcept {
        const auto& t=w.tiles[tile];
        staged.rows[staged.size++]={unsigned(tile),t.food,0,t.wood,0,!outside(tile)};
    });
    if(!impact_stock::apply_filtered(w,footprint,food_total,wood_total,loss,outside))return false;
    for(unsigned i=0;i<staged.size;++i){
        auto& row=staged.rows[i];const auto& actual=w.tiles[row.tile];
        row.food_after=actual.food;row.wood_after=actual.wood;
    }
    evidence=staged;return true;
}
}
