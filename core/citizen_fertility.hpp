#pragma once
#include "world.hpp"
#include "age_fertility.hpp"

namespace genesis::age_fertility {
// All Citizen-aware eligibility and probability callers use one adapter.
// The pure curve remains usable by standalone statistical regressions.
inline unsigned for_citizen(const Citizen& c,std::uint64_t tick,
                            AgingBenefit benefit={}) noexcept {
    if(c.id==1||c.id==2)return scale;
    if(c.id<3||tick<c.birth_tick)return 0;
    return relative(biological_age_years(c,tick),benefit);
}
}
