#pragma once
#if !defined(PG_LAB_CAREER_TIME_EXPERIMENT) || !defined(PG_LAB_CAREER_EVIDENCE) || !defined(PG_MULTI_FIELD_PROBE)
#error "Persistent workplace responsibility requires existing host paid-work and career evidence"
#endif
#include "agriculture.hpp"
#include "workplace_responsibility.hpp"

namespace genesis::farm_responsibility {
using namespace workplace_responsibility;
using Positions=std::array<Position,construction::field_count>;
// Same opt-in profile now includes the store and enclosure. Version 1
// evidence remains readable; version 2 is a different checkpoint layout.
inline constexpr unsigned version=3,role_id=unsigned(Role::farmer);
inline bool valid(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Positions& roles) noexcept {
    for(unsigned i=0;i<roles.size();++i){
        if(!workplace_responsibility::valid(w,knowledge,sites.sites[construction::field_slot(i)],
                                            roles[i],Role::farmer))return false;
        if(roles[i].manager)
            for(unsigned j=0;j<i;++j)if(roles[j].manager==roles[i].manager)return false;
    }
    return true;
}
inline bool appoint(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Positions& roles,unsigned i,
        const Citizen& worker,agriculture::Task action) noexcept {
    if(i>=roles.size()||action==agriculture::Task::none||
       agriculture::role_for_task(action)!=Role::farmer)return false;
    for(const auto& other:roles)if(other.manager==worker.id)return false;
    return workplace_responsibility::appoint(w,knowledge,sites,roles[i],
        construction::field_slot(i),Role::farmer,worker,0);
}
inline bool reconcile(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Positions& roles) noexcept {
    for(unsigned i=0;i<roles.size();++i)
        if(!workplace_responsibility::reconcile(w,knowledge,sites,roles[i],
                construction::field_slot(i),Role::farmer))return false;
    return true;
}
}
