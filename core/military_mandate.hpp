#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military mandates belong to the unified laboratory profile"
#endif
#include "polity_membership.hpp"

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
// Invoked only for an explicit governing decision after reconciliation.
// No automatic decision, recruitment, equipment issuance or war.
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
}
