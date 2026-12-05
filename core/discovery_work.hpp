#pragma once
#include "ecology.hpp"
#include "discovery.hpp"

namespace genesis::discovery {
// Disposable policy: an eligible productive task takes priority over wandering.
// This leaves normal production step_world and its replay rules unchanged.
struct ReserveWork {
    const State& state;
    std::uint64_t cadence;
    const founder_policy::Sanctuary* sanctuary{};
    bool operator()(const World& w,const Citizen& c) const noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
        // Only the mortal already doing the experiment is reserved. Eligible
        // adults keep their other occupations until one of them is chosen.
        if(!cadence||!founder_policy::is_mortal(c.id)||!available(c)||
           inside_sanctuary(c,sanctuary)) return false;
        return is_researcher(state,c.id)&&founder_policy::may_work(c,w.tick+1);
#else
        if(c.id<1||c.id>2||!available(c)||!cadence||
           inside_sanctuary(c,sanctuary)) return false;
        const unsigned owner=static_cast<unsigned>(c.id-1);
        const auto next=w.tick+1; // caller checked clock exhaustion
        if(state.job.active) return state.job.owner==owner;
        const auto& other=w.founders[1-owner];
        // Both participants reserve discretionary time for a local lesson.
        // Do not force reunion or interrupt survival.
        if(next-state.last_teaching>=60&&other.health>=50&&
           other.hunger<12&&other.thirst<12&&
#ifdef PG_D1000_RESEARCH_PROBE
           c.x==other.x&&c.y==other.y) {
#else
           distance_between(c,other)<=2) {
#endif
            for(unsigned i=0;i<2;++i) for(unsigned k=0;k<tech_count;++k) {
                const auto tech=static_cast<Tech>(k);
                if((state.known[1-i]&tech_bit(tech))&&eligible(state.known[i],tech)) return true;
            }
        }
        if(next-state.last_opportunity<cadence) return false;
        const auto& tile=w.tiles[std::size_t(c.y)*width+c.x];
        for(unsigned k=0;k<tech_count;++k)
            if(research_eligible(state,owner,static_cast<Tech>(k),next)&&affordable(tile,rules[k])) return true;
        return false;
#endif
    }
};
inline bool step_with_research(World& w,State& s,Production& p,Event& event,
                               std::uint64_t cadence=normal_cadence,
                               const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    event={};
    if(!detail::step_world_observed(w,p,valid_population,[](TickPhase) noexcept {},
            ReserveWork{s,cadence,sanctuary},NoReserveFood{},NoRecoveryBonus{},
            NaturalFoodRenewal{},ExistingOldAge{},LegacyParentAdmission{},false,sanctuary))
        return false;
    event=advance(w,s,cadence,sanctuary);
    return true;
}
}
