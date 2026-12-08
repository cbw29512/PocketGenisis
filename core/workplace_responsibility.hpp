#pragma once
#include "building_responsibility.hpp"
#include "career_position_evidence.hpp"

namespace genesis::workplace_responsibility {
struct Position : infrastructure::Responsibility {career::ReviewStamp review{};};
using Role=career::registry::Role;
inline constexpr unsigned local_radius=8;
inline constexpr auto absence_grace=ticks_per_year/12;
inline unsigned distance(const Citizen& c,const construction::Site& site) noexcept {
    return unsigned(std::abs(int(c.x)-int(site.tile%width))+
                    std::abs(int(c.y)-int(site.tile/width)));
}
inline career::Rank experience_rank(const Citizen& c,Role role) noexcept {
    const auto id=unsigned(role);
    if(!career::work_time::tracked(id))return career::Rank::apprentice;
    return career::paid_rank(c.career_time.ticks[career::work_time::index(id)],ticks_per_year);
}
inline bool qualified(const World& w,const discovery::State& knowledge,
                      const Citizen& c,Role role) noexcept {
    if(!founder_policy::may_work(c,w.tick))return false;
    switch(role){
    case Role::farmer:return c.farming_lessons==7||discovery::actor_knows(knowledge,c,discovery::farming);
    case Role::livestock_handler:return discovery::actor_knows(knowledge,c,discovery::husbandry);
    case Role::storekeeper:return discovery::actor_knows(knowledge,c,discovery::food_storage);
    default:return false;
    }
}
inline bool valid(const World& w,const discovery::State& knowledge,
        const construction::Site& site,const Position& r,Role role) noexcept {
    if(r.vacancies>r.assignments||r.assignments-r.vacancies!=unsigned(bool(r.manager))||
       bool(r.manager)!=bool(r.since)||bool(r.manager)!=bool(r.last_near)||
       r.since>r.last_near||r.last_near>w.tick||(!r.manager&&r.review.last_age)||
       (r.assignments&&(!site.started||!site.finished)))return false;
    if(!r.manager)return true;
    const auto* c=live_citizen(w,r.manager);
    return site.stage==construction::Stage::complete&&r.since>=site.finished&&c&&
        (!r.review.last_age||(r.review.last_age>=18&&r.review.last_age<=biological_age_years(*c,w.tick)))&&
        qualified(w,knowledge,*c,role)&&career::work_time::tracked(unsigned(role))&&
        c->career_time.ticks[career::work_time::index(unsigned(role))]
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&c->career_time.occupation==unsigned(role)
#endif
        ;
}
inline void record(const World& w,const construction::State& sites,unsigned slot,
                   const Position& r,Role role,career::position::Event e) noexcept {
    career::position::record({w.tick,r.manager,sites.sites[slot].started,
        r.since,r.assignments,r.vacancies,slot,unsigned(role),e});
}
// Called only after the existing owner committed a role-specific paid task.
// Never award a position merely for knowing a technology or choosing work.
inline bool appoint(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Position& r,unsigned slot,Role role,
        Citizen& worker,unsigned work_radius) noexcept {
    if(slot>=sites.sites.size()||!qualified(w,knowledge,worker,role)||!w.tick||
       worker.career_time.last_tick!=w.tick||
       !career::work_time::tracked(unsigned(role))||
       !worker.career_time.ticks[career::work_time::index(unsigned(role))])return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(worker.career_time.last_role!=unsigned(role))return false;
#endif
    const auto& site=sites.sites[slot];
    if(r.manager||r.assignments==UINT64_MAX||site.stage!=construction::Stage::complete||
       !site.finished||site.finished>w.tick||distance(worker,site)>work_radius)return false;
    const auto deployed=career::opportunity({true,qualified(w,knowledge,worker,role),
        site.stage==construction::Stage::complete,distance(worker,site)<=work_radius,false,false});
    return career::registry::admit_project(role,worker,w.tick,[&]() noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!career::work_time::appoint_occupation(worker.career_time,unsigned(role),w.tick))return false;
#endif
        r.manager=worker.id;r.since=r.last_near=w.tick;r.review={};++r.assignments;
        record(w,sites,slot,r,role,career::position::Event::appointed);return true;
    },deployed);
}
inline bool reconcile(World& w,const discovery::State& knowledge,
        const construction::State& sites,Position& r,unsigned slot,Role role) noexcept {
    if(!r.manager)return true;
    using E=career::position::Event;
    const auto& site=sites.sites[slot];
    const auto* c=live_citizen(w,r.manager);
    E reason=E::worker_missing;
    if(!c||!c->health){
        bool dead=false;
        for(std::size_t j=w.archive_count;j>0;--j){
            const auto& d=w.archive[j-1];
            if(d.death_tick!=w.tick)break;
            if(d.citizen.id==r.manager){dead=true;break;}
        }
        if(!dead)return false;
        reason=E::death;
    }else if(site.stage!=construction::Stage::complete)reason=E::ruin;
    else if(!qualified(w,knowledge,*c,role))reason=E::qualification_lost;
    else{
        if(r.last_near>w.tick)return false;
        if(distance(*c,site)<=local_radius)r.last_near=w.tick;
        if(w.tick-r.last_near<absence_grace)return true;
        reason=E::absence;
    }
    if(r.vacancies>=r.assignments)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Only actual site closure displaces the primary occupation. Ordinary
    // temporary qualification loss or absence releases site responsibility
    // without erasing a profession or its earned skills.
    if(reason==E::ruin){
        const auto slot=live_slot(w,r.manager);
        if(slot<2||slot>=live_capacity)return false;
        const auto closed=career::opportunity({true,false,false,false,false,
            site.stage!=construction::Stage::complete});
        if(!career::work_time::displace_on_closure(w.descendants[slot-2].career_time,
                                                   unsigned(role),closed))return false;
    }
#endif
    ++r.vacancies;record(w,sites,slot,r,role,reason);
    r.manager=r.since=r.last_near=0;r.review={};return true;
}
}
