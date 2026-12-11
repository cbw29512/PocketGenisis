#pragma once
#include "construction.hpp"
#include "discovery_work.hpp"

namespace genesis::construction {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Read-only offer; the actual reservation and material debit remain with
// the construction owner. Existing unfinished funded work comes first.
inline unsigned project_offer(const World& w,const discovery::State& research,
        const State& sites,const Citizen& c,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!founder_policy::is_mortal(c.id)||project_for(sites,c.id)>=0||
       discovery::economy_paused(research,&w,sanctuary)||
       !founder_policy::may_work(c,w.tick+1)||!discovery::available(c)||
       sites.pending_builder||!discovery::holder_at(research,c.id))return site_count;
#ifdef PG_LIVESTOCK_PROBE
    for(unsigned j=0;j<site_count;++j)
        if(can_resume_at(w,research,sites,0,j,c))return j;
#endif
    for(unsigned j=0;j<site_count;++j)
        if(can_start_at(w,research,sites,0,j,c))return j;
    return site_count;
}
inline bool claim_project(const State& sites,const Citizen& c,unsigned slot) noexcept {
    if(slot>=site_count||sites.pending_builder||c.id<3)return false;
    sites.pending_builder=c.id;sites.pending_slot=static_cast<std::uint16_t>(slot);return true;
}
#endif
struct ReserveWork {
    const discovery::State& research;
    const State& sites;
    std::uint64_t cadence;
    const founder_policy::Sanctuary* sanctuary{};
    bool operator()(const World& w,const Citizen& c) const noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
        // Research and an admitted build share this citizen's one work action.
        if(founder_policy::is_mortal(c.id)) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto k=project_for(sites,c.id);
#else
            const auto k=active(sites);
#endif
            if(k>=0) {
                const auto& job=sites.sites[unsigned(k)];
                return job.builder==c.id&&discovery::available(c)&&job.tile==location(c);
            }
            if(discovery::ReserveWork{research,cadence,sanctuary}(w,c)) return true;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            return claim_project(sites,c,project_offer(w,research,sites,c,sanctuary));
#else
            if(discovery::economy_paused(research,&w,sanctuary)) return false;
            if(!founder_policy::may_work(c,w.tick+1)||!discovery::available(c)||sites.pending_builder) return false;
            if(!discovery::holder_at(research,c.id)) return false;
#ifdef PG_LIVESTOCK_PROBE
            for(unsigned j=0;j<site_count;++j) if(can_resume_at(w,research,sites,0,j,c)) {
                sites.pending_builder=c.id;sites.pending_slot=static_cast<std::uint16_t>(j);return true;
            }
#endif
            for(unsigned j=0;j<site_count;++j) if(can_start_at(w,research,sites,0,j,c)) {
                sites.pending_builder=c.id;sites.pending_slot=static_cast<std::uint16_t>(j);return true;
            }
            return false;
#endif
        }
#endif
        if(c.id<1||c.id>2||!discovery::available(c)) return false;
        const unsigned owner=static_cast<unsigned>(c.id-1);
        const auto k=active(sites);
        if(k>=0) return sites.sites[k].owner==owner&&sites.sites[k].tile==location(c);
        if(discovery::ReserveWork{research,cadence,sanctuary}(w,c)) return true;
        if(discovery::economy_paused(research,&w,sanctuary)) return false;
#ifdef PG_LIVESTOCK_PROBE
        for(unsigned j=0;j<site_count;++j) if(can_resume_at(w,research,sites,owner,j,c)) return true;
#endif
        for(unsigned j=0;j<site_count;++j) if(can_start(w,research,sites,owner,j)) return true;
        return false;
    }
};
// An interrupted builder returns by the ordinary movement primitive.
// Keep this shared between the direct construction tick and later economic
// policies; neither may teleport a builder or increment labor while moving.
inline bool return_to_project(const World& w,const State& sites,Citizen& c) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    if(!founder_policy::may_work(c,w.tick)||!discovery::available(c)||c.hunger>8||c.thirst>8) return false;
#else
    if(!is_founder(c)||!discovery::available(c)||c.hunger>8||c.thirst>8) return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto k=project_for(sites,c.id);
#else
    const auto k=active(sites);
#endif
    if(k<0) return false;
    const auto& job=sites.sites[unsigned(k)];
#ifdef PG_D1000_RESEARCH_PROBE
    if(job.builder!=c.id||job.tile>=w.tiles.size()||job.tile==location(c)) return false;
#else
    if(job.owner!=c.id-1||job.tile>=w.tiles.size()||job.tile==location(c)) return false;
#endif
    move_toward(w,c,job.tile%width,job.tile/width);return true;
}
#ifdef PG_LIVESTOCK_PROBE
struct ProjectWork {
    const State& sites;
    ReserveWork reserve;
    bool operator()(const World& w,Citizen& c) const noexcept {
        return reserve(w,c)||return_to_project(w,sites,c);
    }
};
#endif
template<class Work=ReserveWork,class Food=NoReserveFood,class Recovery=NoRecoveryBonus,class Renewal=NaturalFoodRenewal,class Validate=decltype(&valid_population),class OldAge=ExistingOldAge>
inline bool step_with_policy(World& w,discovery::State& research,State& sites,Production& p,
                 discovery::Event& re,Event& ce,std::uint64_t cadence,const Work& work,const Food& reserve_food={},const Recovery& recovery={},const Renewal& renewal={},const Validate& validate=valid_population,
                 const OldAge& old_age={}) noexcept {
    re={};ce={};
    const bool building=active(sites)>=0;
    if(!detail::step_world_observed(w,p,validate,[](TickPhase) noexcept {},
                                  work,reserve_food,recovery,renewal,old_age)) return false;
#ifdef PG_D1000_RESEARCH_PROBE
    research.excluded_worker=building?sites.sites[static_cast<unsigned>(active(sites))].builder:sites.pending_builder;
    re=discovery::advance(w,research,cadence);
    research.excluded_worker=0;
    if(re.kind==discovery::EventKind::none) ce=advance(w,research,sites);
    else discard_pending(sites);
#else
    if(building) ce=advance(w,research,sites);
    else {
        const bool researching=discovery::economy_paused(research);
        re=discovery::advance(w,research,cadence);
        if(!researching&&!discovery::economy_paused(research)&&re.kind==discovery::EventKind::none)
            ce=advance(w,research,sites);
        else discard_pending(sites);
    }
#endif
    return true;
}
inline bool step(World& w,discovery::State& research,State& sites,Production& p,
                 discovery::Event& re,Event& ce,std::uint64_t cadence) noexcept {
#ifdef PG_LIVESTOCK_PROBE
    return step_with_policy(w,research,sites,p,re,ce,cadence,ProjectWork{sites,{research,sites,cadence}});
#else
    return step_with_policy(w,research,sites,p,re,ce,cadence,ReserveWork{research,sites,cadence});
#endif
}
}
