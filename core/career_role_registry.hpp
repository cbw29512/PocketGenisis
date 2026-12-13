#pragma once
#include "career_employment.hpp"
#include "world.hpp"
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
#include "work_accident_exposure.hpp"
#endif

namespace genesis::career::registry {
// Stable IDs for existing executable role owners. A temporary project
// reservation is not a permanent full-time employment record.
enum class Role : std::uint16_t { shelter_maintainer=1, builder=2, researcher=3, farmer=4, farm_logistics=5, livestock_handler=6, storekeeper=7, food_preserver=8
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    ,wound_caregiver=9
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,material_processor=10,prospector=11,teacher=13,water_finder=14,waste_handler=15,forager=16,animal_tracker=17,hunter=18,seasonal_observer=19,route_scout=20,carrier=21
#endif
};

inline personality_policy::Intent intent(Role role) noexcept {
    switch(role){
    case Role::shelter_maintainer:return personality_policy::Intent::maintain;
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    case Role::wound_caregiver:return personality_policy::Intent::work;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    case Role::material_processor:return personality_policy::Intent::work;
    case Role::prospector:return personality_policy::Intent::work;
    case Role::teacher:return personality_policy::Intent::research;
    case Role::water_finder:return personality_policy::Intent::work;
    case Role::waste_handler:return personality_policy::Intent::work;
    case Role::forager:return personality_policy::Intent::work;
    case Role::animal_tracker:return personality_policy::Intent::work;
    case Role::hunter:return personality_policy::Intent::work;
    case Role::carrier:return personality_policy::Intent::work;
    case Role::route_scout:return personality_policy::Intent::work;
    case Role::seasonal_observer:return personality_policy::Intent::research;
#endif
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
                          Commit&& commit,Opportunity opportunity=Opportunity::operational) noexcept {
    static_assert(noexcept(commit()),"role owner commit must be noexcept");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(worker.career_time.retired_since||!civilian_work_available(worker,tick))return false;
#endif
    const auto id=static_cast<std::uint16_t>(role);
    const auto preference=intent(role);
    if(preference==personality_policy::Intent::count)return false;
    std::array<employment::Slot,1> slots{{{id,{1,0},0,0,true,opportunity}}};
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
// Preflight credit before committing resources. The callback cannot change
// career_time; only the shared owner credits a completed action.
template<class Commit>
inline bool admit_paid_task(Role role,Citizen& worker,std::uint64_t tick,Commit&& commit) noexcept {
    static_assert(noexcept(commit()),"paid task owner must be noexcept");
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    static_assert(unsigned(Role::farmer)==work_time::first_role&&unsigned(Role::food_preserver)==work_time::last_role);
    if(!work_time::can_credit(worker.career_time,unsigned(role),tick))return false;
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    if(!work_accident::prepare())return false;
#endif
    return admit_project(role,worker,tick,[&]() noexcept {
        if(!commit())return false;
        if(!work_time::credit(worker.career_time,unsigned(role),tick))return false;
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
        work_accident::record(worker,tick,unsigned(role));
#endif
        return true;
    });
#else
    return admit_project(role,worker,tick,commit);
#endif
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// The actual pair owner preflights both exclusive paid action books and
// hazard receipt capacity before invoking a single physical commit.
template<class Commit>
inline bool admit_paid_pair(Role role,Citizen& first,Citizen& second,std::uint64_t tick,Commit&& commit) noexcept {
    static_assert(noexcept(commit()),"paid pair commit must be noexcept");
    if(first.id==second.id||first.action!=Action::idle||second.action!=Action::idle)return false;
    auto a=first.career_time,b=second.career_time;
    if(!work_time::credit(a,unsigned(role),tick)||!work_time::credit(b,unsigned(role),tick))return false;
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    if(!work_accident::prepare(2))return false;
#endif
    return admit_project(role,first,tick,[&]() noexcept {
        return admit_project(role,second,tick,[&]() noexcept {
            if(!commit())return false;
            first.career_time=a;second.career_time=b;
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
            work_accident::record(first,tick,unsigned(role));work_accident::record(second,tick,unsigned(role));
#endif
            return true;
        });
    });
}
#endif
template<class Commit>
inline bool admit_shelter_maintainer(const Citizen& worker,std::uint64_t tick,
                                    Commit&& commit,Opportunity opportunity=Opportunity::operational) noexcept {
    return admit_project(Role::shelter_maintainer,worker,tick,commit,opportunity);
}
}
