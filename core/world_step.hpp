#pragma once
#include "ecology.hpp"

namespace genesis::world_step {
// Laws the running binary will apply. Layout-changing mechanics stay
// compile-time; this record is what a later codec can refuse on mismatch.
// It is not part of either checkpoint, so existing saves keep their bytes.
inline constexpr std::uint16_t legacy_rules_id=17;
inline constexpr std::uint16_t persistable_rules_id=1;
struct Rules {
    std::uint16_t id{};
    std::uint64_t mechanic_bits{};
    std::uint64_t cadence{};
};
inline Rules legacy_rules() noexcept {return Rules{legacy_rules_id,0,0};}
// Elecrow n4r8 probe and the legacy host world. rules.id must be 17.
template<class Observe>
inline bool step(World& w,Production& p,const Rules& rules,const Observe& observe) noexcept {
    if(rules.id!=legacy_rules_id) return false;
    return detail::step_world_observed(w,p,valid_population,observe);
}
inline bool step(World& w,Production& p,const Rules& rules) noexcept {
    return step(w,p,rules,[](TickPhase) noexcept {});
}
}
namespace genesis {
inline bool step_world(World& w,Production& produced) noexcept {
    const world_step::Rules rules=world_step::legacy_rules();
    return world_step::step(w,produced,rules);
}
}
