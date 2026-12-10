#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military training equipment requires the unified laboratory profile"
#endif
#include "military_labor.hpp"
#include "raw_hide_store.hpp"
#include "material_tool_custody_validation.hpp"

namespace genesis::military::training_equipment {
inline constexpr unsigned version=1;
// These are existing *local stone work implements*, not manufactured weapons,
// armor or portable troop supplies. No free tool or combat bonus is created.
// The actual preflight repeats council mandate, adult/consent, rations and
// civilian labor exclusions before placing an existing implement in custody.
inline bool assign_for_volunteer(const World& w,hides::Store& materials,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const infrastructure::Responsibilities& shelters,const Citizen& chair,
        const Citizen& candidate,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary,
        recruitment::Policy policy) noexcept {
    // Numeric conservation does not prove that existing held tools belong to
    // living, colocated active soldiers. Reject forged prior custody before
    // granting another candidate any otherwise valid local equipment.
    if(!hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       candidate.x>=width||candidate.y>=height)return false;
    const auto p=labor::prepare_voluntary_enlistment(w,knowledge,sites,farms,homes,
        shelters,chair,candidate,organization,sanctuary,policy);
    if(p.candidate.pixel!=candidate.id||!recruitment::valid(p.consent)||
       !p.consent.assessed||!p.consent.accepted||
       p.candidate.tick!=w.tick||p.consent.tick!=w.tick)return false;
    const auto tile=unsigned(candidate.y)*width+candidate.x;
    // The tool stays physically at this tile. No duplicate issue, transfer,
    // repair or garment assembly can use it until released.
    return material_tools::assign(materials.tools,tile,candidate.id);
}
// A real credited training action wears one already-produced implement unit.
// All eligibility and paid-time gates remain those of the common service
// owner; a service book cannot be published through this helper.
inline bool credit_training(World& w,Citizen& recruit,hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    // A valid local stock total cannot excuse another phantom, duplicated
    // or misplaced military custodian. Refuse before paid service/tool debit.
    if(recruit.x>=width||recruit.y>=height||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       materials.military_practice_uses==UINT64_MAX)return false;
    const auto tile=unsigned(recruit.y)*width+recruit.x;
    if(materials.tools.custodian[tile]!=recruit.id||
       !materials.tools.remaining[tile])return false;
    return labor::credit(w,recruit,true,sanctuary,[&]() noexcept {
        if(!material_tools::use_assigned(materials.tools,tile,recruit.id))
            return false;
        ++materials.military_practice_uses;
        return true;
    });
}
// A service exit must not leave a paid, physically retained workshop tool
// locked to a civilian. The military service book and conserved custody share
// one synchronous transaction; neither authorization nor ending service
// manufactures another implement, refunds labor, or credits a ration.
//
// The caller supplies an already-verified service discharge decision. This
// helper is deliberately not an autonomous enlistment/discharge scheduler.
template<class Authorized>
inline bool demobilize(const World& w,Citizen& soldier,hides::Store& materials,
        const Authorized& authorized_discharge) noexcept {
    static_assert(noexcept(authorized_discharge()),
                  "discharge authorization must not throw");
    if(soldier.id<3||!soldier.health||soldier.x>=width||soldier.y>=height||
       live_citizen(w,soldier.id)!=&soldier||
       soldier.military_service.status!=service::Status::active||
       !valid_military_service(soldier,w.tick)||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w))return false;
    // Stage all changes to the small service record before any physical debit.
    // The shared service owner rejects invalid dates and non-active records.
    auto next=soldier.military_service;
    if(!service::end(next,w.tick,service::Status::demobilized)||
       !service::valid(next,soldier.id,soldier.birth_tick,w.tick)||
       !authorized_discharge())return false;
    const auto tile=unsigned(soldier.y)*width+soldier.x;
    // The validated world predicate guarantees that any current named
    // checkout is on the soldier's own tile. Release is guarded by the same
    // production/custody conservation ledger and cannot modify a bad book.
    if(materials.tools.custodian[tile]==soldier.id&&
       !material_tools::release(materials.tools,tile,soldier.id))return false;
    // No subsequent failure path exists after the actual stock release.
    soldier.military_service=next;
    return true;
}
} // namespace genesis::military::training_equipment
