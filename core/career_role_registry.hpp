#pragma once
#include "career_employment.hpp"
#include "world.hpp"

namespace genesis::career::registry {
// Stable IDs for existing executable role owners. A temporary project
// reservation is not a permanent full-time employment record.
enum class Role : std::uint16_t { shelter_maintainer=1, builder=2, researcher=3, farmer=4, farm_logistics=5, livestock_handler=6, storekeeper=7, food_preserver=8 };

inline personality_policy::Intent intent(Role role) noexcept {
    switch(role){
    case Role::shelter_maintainer:return personality_policy::Intent::maintain;
    case Role::builder:return personality_policy::Intent::work;
    case Role::researcher:return personality_policy::Intent::research;
    case Role::farmer:case Role::farm_logistics:case Role::livestock_handler:
    case Role::storekeeper:case Role::food_preserver:return personality_policy::Intent::work;
    default:return personality_policy::Intent::count;
    }
}

// Called only after the actual work owner verifies eligibility, locality,
// paid materials (or affordability before commitment), and a vacant project.
// Scratch admission state is discarded; the existing project record owns
// the authoritative reservation and its own completion/release semantics.
template<class Commit>
inline bool admit_project(Role role,const Citizen& worker,std::uint64_t tick,
                          Commit&& commit) noexcept {
    static_assert(noexcept(commit()),"role owner commit must be noexcept");
    const auto id=static_cast<std::uint16_t>(role);
    const auto preference=intent(role);
    if(preference==personality_policy::Intent::count)return false;
    std::array<employment::Slot,1> slots{{{id,{1,0},0,0,true}}};
    const std::array<selection::Option,1> offers{{
        {id,preference,{},50,true,true,false}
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
template<class Commit>
inline bool admit_shelter_maintainer(const Citizen& worker,std::uint64_t tick,
                                    Commit&& commit) noexcept {
    return admit_project(Role::shelter_maintainer,worker,tick,commit);
}
}
