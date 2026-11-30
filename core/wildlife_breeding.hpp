#pragma once
#include "world.hpp"
#include <algorithm>

namespace genesis::wildlife {
// Stable existing species indices; do not reorder.
enum Species : std::size_t { deer,rabbit,boar,cattle,chicken,wolf,bear,species_count };

// Experimental group-scale birth opportunities. NOT literal gestation,
// adult fractions, litter survival or measured local carrying capacities.
// Periods follow contrasting life histories; food/water still limit births.
// Stagger opportunities by tile so the whole world does not breed at once.
struct BreedingRule {unsigned opportunities_ticks, recruits_per_four;};
inline constexpr std::array<BreedingRule,species_count> breeding_candidate{{
    {43200,1}, // deer: slow seasonal breeder approximation
    {3600,3},  // rabbit: high reproductive potential
    {21600,2}, // boar: intermediate
    {43200,1}, // cattle: slower
    {3600,2},  // chicken: faster
    {43200,2}, // wolf: slower, pack recruitment
    {86400,1}, // bear: low recruitment, multi-year interval
}};
inline constexpr std::array<unsigned,species_count> ration_weights{{4,1,3,6,1,4,4}};
inline constexpr unsigned candidate_feeding_ticks=600;
inline bool breeding_due(std::size_t species,std::uint64_t tick,std::size_t tile) noexcept {
    if(species>=species_count||!tick||tick%candidate_feeding_ticks)return false;
    const auto period=breeding_candidate[species].opportunities_ticks/candidate_feeding_ticks;
#ifdef PG_WILDLIFE_SPECIES_CLOCK_PROBE
    // Mobile groups share one species clock. Crossing tile boundaries
    // cannot create a second breeding opportunity within the interval.
    // Species phases are stable and independent of location.
    (void)tile;
    return (tick/candidate_feeding_ticks%period+species%period)%period==0;
#else
    return (tick/candidate_feeding_ticks%period+tile%period)%period==0;
#endif
}
inline unsigned candidate_offspring(unsigned surviving,unsigned cap,std::size_t species) noexcept {
    if(species>=species_count||surviving<2||surviving>=cap)return 0;
    const auto rate=breeding_candidate[species].recruits_per_four;
    return std::min(cap-surviving,std::max(1u,surviving*rate/4));
}
}
