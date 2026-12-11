#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military labor belongs to the unified laboratory profile"
#endif
#include "world.hpp"
#include "project_labor.hpp"
#include "founder_policy.hpp"
#include "portable_supplies.hpp"
#include "military_mandate.hpp"
#include "multi_field.hpp"
#include "building_responsibility.hpp"
#include "military_recruitment.hpp"
#include "military_equipment.hpp"
#include "land_movement.hpp"
#include "career_role_registry.hpp"

namespace genesis::military::labor {
// Reuse the actual late project claim; never create another paid clock.
// This adapter does not enlist, manufacture, supply, or promote anyone.
inline constexpr unsigned version=3;
// This preflight stages only a candidate. It is not a military commission,
// and does not publish service, reserve equipment or debit a second ration.
struct EnlistmentCandidate {
    polity::AuthorityTerm authority{};
    service::Book service_book{};
    std::uint64_t mandate_since{},pixel{},tick{};
};
// Voluntary recruitment must not vacate a sole staffed workplace or
// abandon funded construction/research. Reuse existing responsibility
// owners; a future paid succession can release the worker first.
// A named shelter caretaker must first receive an actual paid replacement
// or release under the existing responsibility owner; enlistment is not
// permission to abandon the hut or clone its labor capacity.
inline bool shelter_release_ready(const infrastructure::Responsibilities& shelters,
        std::uint64_t pixel) noexcept {
    if(pixel<3)return false;
    for(const auto& role:shelters)if(role.manager==pixel)return false;
    return true;
}
inline bool civilian_release_ready(const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const infrastructure::Responsibilities& shelters,std::uint64_t pixel) noexcept {
    return pixel>=3&&!multi_field::has_primary(farms,pixel)&&
        construction::project_for(sites,pixel)<0&&!discovery::is_researcher(knowledge,pixel)&&
        shelter_release_ready(shelters,pixel);
}
inline EnlistmentCandidate prepare_enlistment(const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const infrastructure::Responsibilities& shelters,const Citizen& chair,
        const Citizen& applicant,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||chair.id==applicant.id||
       applicant.id<3||live_citizen(w,applicant.id)!=&applicant||
       applicant.x>=width||applicant.y>=height||
       !founder_policy::may_work(applicant,w.tick)||
       // Military adulthood is fixed at 18, independent of civilian life-stage policy.
       applicant.health>100||biological_age_years(applicant,w.tick)<18||
       applicant.action!=Action::idle||
       !valid_military_service(applicant,w.tick)||!valid_career_time(applicant,w.tick)||
       !civilian_work_available(applicant,w.tick)||
       applicant.career_time.last_tick>=w.tick||
       // A retained primary civilian job is not spare military labor.
       applicant.career_time.occupation||
       project_labor::blocked(w,applicant.id)||
       !civilian_release_ready(knowledge,sites,farms,shelters,applicant.id)||
       !portable::ration_ready(applicant,w.tick)||
       (sanctuary&&(!founder_policy::valid(*sanctuary)||
        founder_policy::contains(*sanctuary,applicant.x,applicant.y))))return {};
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
        chair,organization,sanctuary);
    if(!term.organization||
       polity::membership(w,sites,farms,homes,applicant).polity!=term.organization)return {};
    const auto permission=mandate::for_term(farms,term);
    if(!permission)return {};
    auto staged=applicant;
    // The callback below only stages a local copy. The future transaction
    // must check actual individual consent and equipment before committing it.
    if(!service::enlist(staged.military_service,applicant.id,applicant.birth_tick,
            w.tick,organization,applicant.career_time.occupation,
            []() noexcept{return true;})||
       !valid_military_service(staged,w.tick))return {};
    return {term,staged.military_service,permission,applicant.id,w.tick};
}
// The government may nominate a staged candidate, but the individual still
// must accept a distinct D100 voluntary decision. Absent an approved chance,
// recruitment remains fail-closed. Equipment and final service publication
// remain separate conserved transactions not performed by this probe.
struct VoluntaryCandidate {
    EnlistmentCandidate candidate{};
    recruitment::Consent consent{};
};
inline VoluntaryCandidate prepare_voluntary_enlistment(const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const infrastructure::Responsibilities& shelters,const Citizen& chair,
        const Citizen& applicant,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary,
        recruitment::Policy policy) noexcept {
    if(!policy.configured)return {};
    const auto candidate=prepare_enlistment(w,knowledge,sites,farms,homes,
        shelters,chair,applicant,organization,sanctuary);
    if(!candidate.pixel||candidate.tick!=w.tick)return {};
    const auto consent=recruitment::decide(w,applicant,candidate.authority,policy);
    if(!recruitment::valid(consent)||!consent.assessed||!consent.accepted||
       consent.pixel!=candidate.pixel||consent.organization!=organization||
       consent.chair!=candidate.authority.chair||
       consent.term_formed!=candidate.authority.formed||
       consent.term_since!=candidate.authority.since||consent.tick!=candidate.tick)
        return {};
    return {candidate,consent};
}
inline bool eligible(const World& w,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return c.id>=3&&c.health&&c.health<=100&&c.x<width&&c.y<height&&
        (!sanctuary||founder_policy::valid(*sanctuary))&&live_citizen(w,c.id)==&c&&
        c.birth_tick<=w.tick&&biological_age_years(c,w.tick)>=18&&c.action==Action::idle&&
        valid_military_service(c,w.tick)&&valid_career_time(c,w.tick)&&
        c.military_service.status==service::Status::active&&
        service::runtime_admitted(c.military_service)&&
        !c.career_time.retired_since&&portable::ration_ready(c,w.tick)&&
        c.career_time.last_tick<w.tick&&
        c.military_service.last_action<w.tick&&c.military_service.enlisted<w.tick&&
        !(sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y));
}
// Actual portable rations are a mandatory readiness gate. The future
// duty owner must still verify the authority, equipment, actual operation
// and any additional supplies; ordinary survival consumes the carried
// portions, never an additional automatic duty debit.
template<class Commit>
inline bool credit(World& w,Citizen& c,bool training,
        const founder_policy::Sanctuary* sanctuary,const Commit& actual_duty) noexcept {
    static_assert(noexcept(actual_duty()),"military duty owner must not throw");
    if(!project_labor::active||!eligible(w,c,sanctuary))return false;
    const auto slot=live_slot(w,c.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot])return false;
    // Stage the next service record and shared adult labor budget before
    // invoking a physical duty owner. An invalid or overflowing record
    // must never spend rations, supplies, or a paid action.
    auto next=c;
    if(!service::credit(next.military_service,w.tick,training,[]() noexcept{return true;})||
       !valid_military_service(next,w.tick)||!actual_duty())return false;
    c.military_service=next.military_service;
    project_labor::used(w,c.id);
    return true;
}
}
#include "military_equipment_delivery.hpp"
