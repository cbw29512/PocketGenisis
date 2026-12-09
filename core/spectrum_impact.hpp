#pragma once
#include "world_event_spectrum.hpp"
#include "impact_stock.hpp"
#include "founder_policy.hpp"
#include "regional_weather.hpp"

namespace genesis::spectrum_impact {
// Fictional stock-damage candidate: preserve the former half-stock
// maximum and scale it by the actual activated severity.
// Threat: old diamond; severe: existing climate region; world-shattering:
// entire map. This is not an empirical impact or climate model.
inline constexpr unsigned version=8,radius=2,loss_percent=50;
constexpr unsigned damage_percent(event_spectrum::Severity severity) noexcept {
    return unsigned(severity)*loss_percent/10;
}
inline constexpr unsigned footprint_capacity=unsigned(width)*height;
struct TileDebit {
    unsigned tile{},food_before{},food_after{},wood_before{},wood_after{};
    bool protected_tile{};
    unsigned forage_before{},forage_after{};
};
struct Evidence {
    std::array<TileDebit,footprint_capacity> rows{};
    unsigned size{};
};
inline constexpr std::uint64_t domain=UINT64_C(0x53504543494d5043);
constexpr bool admitted(const event_spectrum::Proposal& p) noexcept {
    // Geological catastrophes share the physical stock/fabric owner.
    // Only the asteroid family is admitted by the separate mortality owner.
    return (p.family==event_spectrum::Family::asteroid||
            p.family==event_spectrum::Family::geological)&&
           p.band==event_spectrum::Band::catastrophic&&p.conditional_face==10&&
           unsigned(p.severity)>=1&&unsigned(p.severity)<=10;
}
inline unsigned center(std::uint64_t seed,std::uint64_t year) noexcept {
    Rng root{seed^domain}, draw{root.next()^year};
    std::uint32_t tile{};draw.bounded(width*height,tile);return tile;
}
inline impact_stock::Footprint footprint(unsigned tile,event_spectrum::Severity severity) noexcept {
    using S=event_spectrum::Severity;
    using Shape=impact_stock::Shape;
    const auto damage=damage_percent(severity);
    if(severity==S::world_shattering)return {tile,0,damage,Shape::world};
    if(unsigned(severity)>=unsigned(S::severe))return {tile,regional_weather::region_size,damage,Shape::region};
    return {tile,radius,damage,Shape::diamond};
}
inline bool apply(World& w,const event_spectrum::Proposal& p,
        const founder_policy::Sanctuary* sanctuary,std::uint64_t& food_total,
        std::uint64_t& wood_total,impact_stock::Loss& loss,Evidence& evidence) noexcept {
    evidence.size=0;
    if(!admitted(p)||p.tick!=w.tick||!event_spectrum::same(p,event_spectrum::schedule(w.seed,p.year))||
       !sanctuary||!founder_policy::valid(*sanctuary)||sanctuary->columns!=1||sanctuary->rows!=1)return false;
    const auto outside=[&](std::size_t tile) noexcept {
        return !sanctuary||!founder_policy::contains(*sanctuary,tile%width,tile/width);
    };
    const auto area=footprint(center(w.seed,p.year),p.severity);
    if(!impact_stock::valid(w,area))return false;
    // Stage only the used prefix in caller-owned bounded storage. Do not
    // clear/copy an entire map on ordinary ticks or local impacts.
    unsigned count=0;
    impact_stock::each(area,[&](std::size_t tile) noexcept {
        const auto& t=w.tiles[tile];
        evidence.rows[count++]={unsigned(tile),t.food,0,t.wood,0,!outside(tile)};
    });
    if(!impact_stock::apply_filtered(w,area,food_total,wood_total,loss,outside))return false;
    for(unsigned i=0;i<count;++i){
        auto& row=evidence.rows[i];const auto& actual=w.tiles[row.tile];
        row.food_after=actual.food;row.wood_after=actual.wood;
    }
    evidence.size=count;return true;
}
}
