#pragma once
#include "mortality.hpp"
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "family_rules.hpp"
#endif
#include <algorithm>

namespace genesis {
// Simulation-only basis points; calibrate over many seeds before release.
inline unsigned birth_risk(const Citizen& a,const Citizen& b) noexcept {
    const int health=std::min(a.health,b.health);
    const int need=std::max({a.hunger,a.thirst,b.hunger,b.thirst});
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    const int nutrition=std::min(a.nutrition_condition,b.nutrition_condition);
    const int nutrition_penalty=int(family_rules::nutrition_birth_risk_per_missing_point)*(100-nutrition);
    return static_cast<unsigned>(std::min(2000,100+10*(100-health)+
        5*std::max(0,need-24)+nutrition_penalty));
#else
    return static_cast<unsigned>(std::min(1500,100+10*(100-health)+5*std::max(0,need-24)));
#endif
}
inline void apply_birth_health(World& w,Citizen& child,const Citizen& a,const Citizen& b) noexcept {
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    child.nutrition_condition=static_cast<std::uint8_t>(
        (unsigned(a.nutrition_condition)+unsigned(b.nutrition_condition))/2);
#endif
    const auto risk=birth_risk(a,b);
    std::uint32_t roll{};
    // A separate stream prevents health draws from perturbing inherited traits.
    w.streams[health_events].bounded(10000,roll);
    if(roll<risk/5) {
        child.birth_outcome=BirthOutcome::fatal;
        child.health=0;
    } else if(roll<risk) {
        child.birth_outcome=BirthOutcome::complicated;
        child.health=35;
    }
}
} // namespace genesis
