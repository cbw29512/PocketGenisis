#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military mandates belong to the unified laboratory profile"
#endif
#include "polity_membership.hpp"
#include "decision_probability.hpp"
#include "military_recruitment.hpp"

namespace genesis::military::mandate {
// Pass a freshly validated local authority term, never a historical one.
// Permission is not individual consent or actual operational readiness.
template<class Farms>
inline std::uint64_t for_term(const Farms& farms,const polity::AuthorityTerm& term) noexcept {
    if(!term.organization||!term.chair)return 0;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store==term.organization&&office.chair==term.chair&&
           office.since==term.since&&office.formed==term.formed)return office.mandate_since;
    }
    return 0;
}
// Shared governing transition after reconciliation. Permission does not
// grant recruitment, equipment, supplies or war.
template<class Farms>
inline bool decide(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,const housing::State& homes,
        const Citizen& chair,std::uint64_t organization,bool grant,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,chair,organization,sanctuary);
    if(!term.organization||!w.tick)return false;
    for(unsigned i=0;i<construction::store_count;++i){
        auto& office=food_council::at(farms,i);
        if(office.store!=term.organization||office.chair!=term.chair)continue;
        if(office.mandate_last_decision>=w.tick||bool(office.mandate_since)==grant)return false;
        auto next=office;
        next.mandate_since=grant?w.tick:0;
        next.mandate_last_decision=w.tick;
        if(!food_council::valid(next,w.tick))return false;
        office=next;return true;
    }
    return false;
}

// A provisional personal D100 policy for standing defensive authorization.
// Use the actual chair's combat inclination, not a global war-event roll.
// The review face is stable for the entire office term and calendar year;
// a refused review cannot be rerolled by calling the scheduler again.
inline bool willing(const World& w,const Citizen& chair,
        const polity::AuthorityTerm& term) noexcept {
    if(!w.tick||term.chair!=chair.id||!term.organization||!term.since||
       !term.formed||term.since>w.tick||!chair.health||chair.health>100||
       chair.combat_inclination>100)return false;
    const auto policy=recruitment::provisional_policy(chair.combat_inclination);
    if(!policy.configured||!policy.acceptance_faces)return false;
    auto identity=capability::individual(w.seed,chair.id,UINT64_C(0x4D494C4D414E4431));
    Rng organization{identity.next()^term.organization};
    Rng office{organization.next()^term.since};
    Rng generation{office.next()^term.formed};
    Rng review{generation.next()^(w.tick/ticks_per_year)};
    std::uint32_t face{};
    return review.bounded(decision_probability::faces,face)&&
        probability::succeeds_on<decision_probability::faces>(face,policy.acceptance_faces);
}
// Review at the first annual boundary after a term starts and on each
// later annual boundary. Never grant a new term inherited permission.
// No per-tick rerolls or new persistent state. Existing transition
// validation is the only publisher of a change in authorization.
template<class Farms>
inline unsigned advance(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||w.tick%ticks_per_year||!food_council::valid_all(farms,w.tick))return 0;
    unsigned changed=0;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(!office.chair||!office.store||office.since>=w.tick||
           office.mandate_last_decision>=w.tick)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(!term.organization)continue;
        const bool grant=willing(w,*chair,term);
        if(bool(office.mandate_since)!=grant&&
           decide(w,knowledge,sites,farms,homes,*chair,term.organization,grant,sanctuary))
            ++changed;
    }
    return changed;
}
}
