#pragma once
#include "mortality.hpp"
#include "probability.hpp"
#include <algorithm>

namespace genesis {
// Simulation-only basis points; calibrate over many seeds before release.
inline unsigned birth_risk(const Citizen& a,const Citizen& b) noexcept {
    const int health=std::min(a.health,b.health);
    const int need=std::max({a.hunger,a.thirst,b.hunger,b.thirst});
    return static_cast<unsigned>(std::min(1500,100+10*(100-health)+5*std::max(0,need-24)));
}
// Preserve the existing 10,000-face precision exception and one draw.
inline constexpr BirthOutcome birth_outcome(unsigned risk,unsigned roll) noexcept {
    if(risk>1500)return BirthOutcome::normal;
    const auto fatal=risk/5;
    const std::array<unsigned,3> faces{{fatal,risk-fatal,10000-risk}};
    constexpr std::array<BirthOutcome,3> outcomes{{
        BirthOutcome::fatal,BirthOutcome::complicated,BirthOutcome::normal}};
    std::size_t selected{};
    return probability::select_face<10000>(faces,roll,selected)?outcomes[selected]:BirthOutcome::normal;
}
inline void apply_birth_health(World& w,Citizen& child,const Citizen& a,const Citizen& b) noexcept {
    const auto risk=birth_risk(a,b);
    std::uint32_t roll{};
    // A separate stream prevents health draws from perturbing inherited traits.
    w.streams[health_events].bounded(10000,roll);
    const auto outcome=birth_outcome(risk,roll);
    if(outcome==BirthOutcome::fatal) {
        child.birth_outcome=BirthOutcome::fatal;
        child.health=0;
    } else if(outcome==BirthOutcome::complicated) {
        child.birth_outcome=BirthOutcome::complicated;
        child.health=35;
    }
}
} // namespace genesis
