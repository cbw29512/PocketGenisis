#pragma once
#ifndef PG_AGE_FERTILITY_LAB_PROBE
#error "Annual mortal conception requires age fertility"
#endif
#include "age_fertility.hpp"
#include "parent_tiles.hpp"
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#if !defined(PG_LAB_PRIMITIVE_MORTALITY) || defined(ARDUINO) || defined(ESP_PLATFORM)
#error "Family window calibration requires the disposable full-engine host profile"
#endif
#include "family_eligibility.hpp"
#include "age_nutrition.hpp"
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
#include "reproductive_drive.hpp"
#endif

namespace genesis::annual_family {
inline constexpr std::uint64_t interval=600;
inline constexpr unsigned slots=static_cast<unsigned>(ticks_per_year/interval);
static_assert(ticks_per_year%interval==0&&slots>0);
inline constexpr unsigned base_faces=250; // Legacy profile baseline.
inline constexpr std::uint64_t year_at(std::uint64_t tick) noexcept {
    return tick?(tick-1)/ticks_per_year+1:0;
}
// Stable dates stagger adults across existing biological pulses. No new
// Citizen timer, random scheduling state or tick-by-tick decision draw.
inline constexpr unsigned slot(std::uint64_t seed,std::uint64_t id,std::uint64_t year) noexcept {
    return unsigned((seed%slots+id%slots+(year?year-1:0)%slots)%slots)+1;
}
inline constexpr bool due(std::uint64_t seed,std::uint64_t id,std::uint64_t tick) noexcept {
    return id>=3&&tick&&tick%interval==0&&
        unsigned((tick-1)%ticks_per_year/interval)+1==slot(seed,id,year_at(tick));
}
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
static_assert(family_rules::opportunity_pulses>0&&family_rules::opportunity_pulses<=slots);
inline constexpr unsigned window_start(std::uint64_t seed,std::uint64_t id,std::uint64_t year) noexcept {
    // Distribute starts directly across the valid start slots, rather than
    // folding a 72-slot draw onto a smaller range (which biases early slots).
    const auto starts=slots-family_rules::opportunity_pulses+1;
    return 1+unsigned((seed%starts+id%starts+(year?year-1:0)%starts)%starts);
}
inline bool draw_used(const Citizen& c,std::uint64_t year) noexcept {
    return c.last_reproductive_draw_tick&&year_at(c.last_reproductive_draw_tick)==year;
}
inline bool window_open(std::uint64_t seed,const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id<3||!tick||tick%interval)return false;
    const auto year=year_at(tick);
    if(draw_used(c,year))return false;
    const auto pulse=unsigned((tick-1)%ticks_per_year/interval)+1;
    const auto first=window_start(seed,c.id,year);
    return pulse>=first&&pulse-first<family_rules::opportunity_pulses;
}
#endif
// Calculate and retain the exact inputs once for the real draw and its evidence.
struct Odds {unsigned base{},fertility{},health_bps{10000},nutrition_odds_bps{10000},motivation_bps{10000},effective{};};
inline Odds odds(const Citizen& a,const Citizen& b,std::uint64_t tick) noexcept {
    const auto fertility=age_fertility::pair(
        age_fertility::for_parent(a.id,a.birth_tick,tick,ticks_per_year),
        age_fertility::for_parent(b.id,b.birth_tick,tick,ticks_per_year));
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    // Equal 50% peak/full-health baseline for every pair. Age, the weaker
    // parent's health, chronic food adequacy and local motivation are separate.
    constexpr auto base=family_rules::base_conception_faces;
    const auto health=100u*std::min<unsigned>(a.health,b.health);
    const auto nutrition_odds=nutrition::conception_odds_multiplier_bps(
        std::min<unsigned>(a.nutrition_condition,b.nutrition_condition));
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    const auto motivation=reproductive_drive::motivation_bps(a,b);
#else
    constexpr unsigned motivation=10000;
#endif
    constexpr std::uint64_t denominator=std::uint64_t(age_fertility::scale)*
        age_fertility::scale*age_fertility::scale;
    const auto pre_nutrition=static_cast<unsigned>(
        (std::uint64_t(base)*fertility*health*motivation+denominator/2)/denominator);
    // The published 0.91 is an odds ratio, not a 9% probability reduction.
    const auto odds_denominator=std::uint64_t(family_rules::dice_faces-pre_nutrition)*10000u+
        std::uint64_t(pre_nutrition)*nutrition_odds;
    const auto odds_numerator=std::uint64_t(family_rules::dice_faces)*
        pre_nutrition*nutrition_odds;
    const auto effective=static_cast<unsigned>((odds_numerator+odds_denominator/2)/odds_denominator);
    return {base,fertility,health,nutrition_odds,motivation,std::min(base,effective)};
#else
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    const auto base=reproductive_drive::chance(a,b)*10u;
#else
    constexpr auto base=base_faces;
#endif
    const auto effective=(base*fertility+age_fertility::scale/2)/age_fertility::scale;
    return {base,fertility,10000,10000,10000,effective};
#endif
}
inline unsigned chance(const Citizen& a,const Citizen& b,std::uint64_t tick) noexcept {
    return odds(a,b,tick).effective;
}
// The caller already admitted a nonzero 600-tick pulse. Invert the
// scheduled-slot formula once, rather than divide the 64-bit clock and
// seed repeatedly for every citizen on both population passes.
inline constexpr unsigned due_residue(std::uint64_t seed,std::uint64_t tick) noexcept {
    const auto year=year_at(tick);
    const auto pulse=unsigned((tick-1)%ticks_per_year/interval);
    const auto shift=unsigned((seed%slots+(year-1)%slots)%slots);
    return (pulse+slots-shift)%slots;
}
inline Rng local_rng(std::uint64_t seed,std::uint64_t id,std::uint64_t year,
                     std::uint64_t domain) noexcept {
    Rng source{seed^domain};Rng individual{source.next()^id};
    return Rng{individual.next()^year};
}
inline unsigned roll(std::uint64_t seed,std::uint64_t id,std::uint64_t year) noexcept {
    auto rng=local_rng(seed,id,year,UINT64_C(0x414e4e46414d3031));
    std::uint32_t value{};
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    rng.bounded(family_rules::dice_faces,value);
#else
    rng.bounded(1000,value);
#endif
    return value;
}
// At most five clipped row ranges for the existing radius-two neighborhood.
// Select a randomized starting candidate, then skip self or newly busy slots.
// No all-world pair enumeration, rejection loop or extra map-sized storage.
inline std::size_t partner(const detail::ParentTiles& index,const Citizen& c,
                           std::size_t self,const std::array<bool,live_capacity>& busy,
                           std::uint64_t seed,std::uint64_t year
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
                           ,const World* world=nullptr
#endif
                           ) noexcept {
    struct Range{std::size_t start{},count{};};
    constexpr int radius=
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        family_rules::meeting_radius;
#else
        2;
#endif
    std::array<Range,2*radius+1> rows{};std::size_t count=0,total=0;
    detail::local_rows(c,radius,[&](std::uint16_t first,std::uint16_t last) noexcept {
        const auto end=index.keys.begin()+index.count;
        const auto lo=std::lower_bound(index.keys.begin(),end,std::uint32_t(first)<<16);
        const auto hi=std::upper_bound(lo,end,(std::uint32_t(last)<<16)|0xffffu);
        const auto n=std::size_t(hi-lo);
        if(n){rows[count++]={std::size_t(lo-index.keys.begin()),n};total+=n;}
    });
    if(total<=1)return live_capacity;
    auto rng=local_rng(seed,c.id,year,UINT64_C(0x414e4e5041495231));
    std::uint32_t offset{};rng.bounded(static_cast<std::uint32_t>(total),offset);
    std::size_t row=0,pos=offset;
    while(pos>=rows[row].count){pos-=rows[row].count;++row;}
    for(std::size_t visited=0;visited<total;++visited){
        const auto candidate=std::size_t(index.keys[rows[row].start+pos]&0xffffu);
        if(candidate!=self&&!busy[candidate]
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
           &&(!world||family_rules::reachable(*world,c,world->descendants[candidate-2],family_rules::meeting_radius))
#endif
           )return candidate;
        if(++pos==rows[row].count){pos=0;if(++row==count)row=0;}
    }
    return live_capacity;
}
}
