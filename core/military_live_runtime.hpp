#pragma once
#ifndef PG_LAB_MILITARY_VOLUNTEER_RUNTIME_EXPERIMENT
#error "Military enlistment runtime is deliberately disabled without an explicit policy"
#endif
#ifndef PG_MILITARY_VOLUNTEER_FACES
#error "Configured consent policy is required"
#endif
#include "military_admission_schedule.hpp"
#include "military_equipment_delivery_schedule.hpp"

namespace genesis::military::live_runtime {
// These receipts are transient until the common immutable event-segment
// owner admits them. The actual Citizen/gear/stock owners persist outcomes.
inline constexpr unsigned version=1;
inline constexpr unsigned consent_faces=PG_MILITARY_VOLUNTEER_FACES;
static_assert(consent_faces>=1&&consent_faces<decision_probability::faces);
struct Receipt {
    admission_schedule::Receipt enlistment{};
    delivery_schedule::Receipt delivery{};
};

// Full-owner consistency is a failure, not an empty opportunity. A missing
// candidate, asset or transport worker is an ordinary (successful) no-op.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary,Receipt& result) noexcept {
    result={};
    if(!w.tick||!project_labor::active||!hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       !admission::valid_custody(w,stock)||
       stock.manufactured!=materials.equipment_made)return false;
    constexpr recruitment::Policy policy{true,consent_faces};
    // Issue first when locally delivered gear already exists; any person
    // admitted now is excluded by shared labor from a later delivery.
    (void)admission_schedule::advance(w,knowledge,sites,farms,homes,shelters,
        stock,materials,sanctuary,policy,result.enlistment);
    (void)delivery_schedule::advance(w,knowledge,sites,farms,homes,shelters,
        stock,materials,sanctuary,policy,result.delivery);
    return hides::valid(materials,w.tick)&&
           material_tools::custodians_match_world(materials.tools,w)&&
           admission::valid_custody(w,stock)&&
           stock.manufactured==materials.equipment_made;
}
} // namespace genesis::military::live_runtime
