#pragma once
#include "ecology.hpp"

namespace genesis::world_step {
// Laws the running binary will apply. Layout-changing mechanics stay
// compile-time; this record is what a later codec can refuse on mismatch.
// It is not part of either checkpoint, so existing saves keep their bytes.
inline constexpr std::uint16_t legacy_rules_id=17;
// Version 2 includes the land-only bounded pathfinder and deterministic detours.
inline constexpr std::uint16_t persistable_rules_id=2;
// Runtime profile only. Integrated codecs use 1-4 and 9-15, and the legacy
// codec uses 17. 16 is not written into either checkpoint (WP02 / P0-8).
inline constexpr std::uint16_t garden_rules_id=16;
inline constexpr std::uint64_t garden_sanctuary_renewal=std::uint64_t{1}<<0;
inline constexpr std::uint64_t garden_birthday_mortality=std::uint64_t{1}<<1;
inline constexpr std::uint64_t garden_mortal_parents=std::uint64_t{1}<<2;
inline constexpr std::uint64_t garden_protect_watchers=std::uint64_t{1}<<3;
struct Rules {
    std::uint16_t id{};
    std::uint64_t mechanic_bits{};
    std::uint64_t cadence{};
};
inline Rules legacy_rules() noexcept {return Rules{legacy_rules_id,0,0};}
inline Rules garden_rules() noexcept {
    return Rules{garden_rules_id,
        garden_sanctuary_renewal|garden_birthday_mortality|
        garden_mortal_parents|garden_protect_watchers,0};
}
// Elecrow n4r8 probe and the legacy host world. rules.id must be 17.
template<class Observe>
inline bool step(World& w,Production& p,const Rules& rules,const Observe& observe) noexcept {
    if(rules.id!=legacy_rules_id) return false;
    return detail::step_world_observed(w,p,valid_population,observe);
}
inline bool step(World& w,Production& p,const Rules& rules) noexcept {
    return step(w,p,rules,[](TickPhase) noexcept {});
}
// Garden ecology tick. Sanctuary phase changes stay in garden::step.
// The policy objects are the laws; mechanic_bits only records them.
template<class Renewal,class OldAge,class Admit>
inline bool step(World& w,Production& p,const Rules& rules,const Renewal& renewal,
                 const OldAge& old_age,const Admit& admit,bool protect_watchers,
                 const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(rules.id!=garden_rules_id) return false;
    return detail::step_world_observed(w,p,valid_population,[](TickPhase) noexcept {},
        NoDiscretionaryWork{},NoReserveFood{},NoRecoveryBonus{},renewal,old_age,admit,
        protect_watchers,sanctuary);
}
}
namespace genesis {
inline bool step_world(World& w,Production& produced) noexcept {
    const world_step::Rules rules=world_step::legacy_rules();
    return world_step::step(w,produced,rules);
}
}
