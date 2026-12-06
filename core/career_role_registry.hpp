#pragma once
#include "career_employment.hpp"
#include "world.hpp"

namespace genesis::career::registry {
// Stable role IDs; only this role is bound to existing authoritative work.
// This is responsibility for a real shelter, not a full-time job promise.
enum class Role : std::uint16_t { shelter_maintainer=1 };
inline constexpr std::uint16_t shelter_maintainer=
    static_cast<std::uint16_t>(Role::shelter_maintainer);

// Called only after the infrastructure owner verifies a paid local repair,
// actual qualification, a vacant responsibility and no other assignment.
// Scratch employment state is never persisted: the existing site manager
// and its assignment counter remain the authoritative occupancy record.
template<class Commit>
inline bool admit_shelter_maintainer(const Citizen& worker,std::uint64_t tick,
                                    Commit&& commit) noexcept {
    static_assert(noexcept(commit()),"role owner commit must be noexcept");
    std::array<employment::Slot,1> slots{{{shelter_maintainer,{1,0},0,0,true}}};
    const std::array<selection::Option,1> offers{{
        {shelter_maintainer,personality_policy::Intent::maintain,{},50,true,true,false}
    }};
    employment::State state{};
    unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    initial_age=worker.initial_age_years;
#endif
    // A single actual vacancy consumes no die. The underlying owner has
    // already established survival priority by the successful work action.
    return employment::admit(slots,state,worker.id,tick,worker.birth_tick,
        initial_age,ticks_per_year,worker.health!=0,true,offers,worker.personality,
        selection::no_roll,[&](employment::Entry) noexcept {return commit();});
}
}
