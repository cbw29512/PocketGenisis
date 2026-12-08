#pragma once
#if !defined(PG_LAB_CAREER_TIME_EXPERIMENT) || !defined(PG_LAB_CAREER_EVIDENCE) || !defined(PG_MULTI_FIELD_PROBE)
#error "Persistent farm responsibility requires the existing host paid-work and career evidence owners"
#endif
#include "agriculture.hpp"
#include "building_responsibility.hpp"
#include "career_position_evidence.hpp"

namespace genesis::farm_responsibility {
using Position=infrastructure::Responsibility;
using Positions=std::array<Position,construction::field_count>;
inline constexpr unsigned version=1,role_id=unsigned(career::registry::Role::farmer);
inline constexpr unsigned local_radius=8;
inline constexpr auto absence_grace=ticks_per_year/12;
inline bool qualified(const World& w,const discovery::State& knowledge,const Citizen& c) noexcept {
    // Survival stress is temporary; it cannot erase a career.
    return founder_policy::may_work(c,w.tick)&&
        (c.farming_lessons==7||discovery::actor_knows(knowledge,c,discovery::farming));
}
inline unsigned distance(const Citizen& c,const construction::Site& site) noexcept {
    return unsigned(std::abs(int(c.x)-int(site.tile%width))+
                    std::abs(int(c.y)-int(site.tile/width)));
}
inline bool valid(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Positions& roles) noexcept {
    for(unsigned i=0;i<roles.size();++i){
        const auto& r=roles[i];const auto& site=sites.sites[construction::field_slot(i)];
        if(r.vacancies>r.assignments||r.assignments-r.vacancies!=unsigned(bool(r.manager))||
           bool(r.manager)!=bool(r.since)||bool(r.manager)!=bool(r.last_near)||
           r.since>r.last_near||r.last_near>w.tick||
           (r.assignments&&(!site.started||!site.finished)))return false;
        if(!r.manager)continue;
        const auto* c=live_citizen(w,r.manager);
        if(site.stage!=construction::Stage::complete||r.since<site.finished||
           !c||!qualified(w,knowledge,*c)||!c->career_time.ticks[role_id-career::work_time::first_role])
            return false;
        for(unsigned j=0;j<i;++j)if(roles[j].manager==r.manager)return false;
    }
    return true;
}
inline void record(const World& w,const construction::State& sites,unsigned i,
                   const Position& r,career::position::Event e) noexcept {
    const auto slot=construction::field_slot(i);
    career::position::record({w.tick,r.manager,sites.sites[slot].started,
        r.since,r.assignments,r.vacancies,slot,role_id,e});
}
// Only actual completed paid crop work, never logistics or a research flag,
// can fill a real vacant field responsibility. Existing owner keeps the job.
inline bool appoint(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Positions& roles,unsigned i,
        const Citizen& worker,agriculture::Task action) noexcept {
    if(i>=roles.size()||action==agriculture::Task::none||
       agriculture::role_for_task(action)!=career::registry::Role::farmer||
       !qualified(w,knowledge,worker)||!w.tick||
       worker.career_time.last_tick!=w.tick||
       !worker.career_time.ticks[role_id-career::work_time::first_role])return false;
    auto& r=roles[i];const auto& site=sites.sites[construction::field_slot(i)];
    if(r.manager||r.assignments==UINT64_MAX||site.stage!=construction::Stage::complete||
       !site.finished||site.finished>w.tick||distance(worker,site))return false;
    for(const auto& other:roles)if(other.manager==worker.id)return false;
    return career::registry::admit_project(career::registry::Role::farmer,worker,w.tick,[&]() noexcept {
        r.manager=worker.id;r.since=r.last_near=w.tick;++r.assignments;
        record(w,sites,i,r,career::position::Event::appointed);return true;
    });
}
inline bool reconcile(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Positions& roles) noexcept {
    using E=career::position::Event;
    for(unsigned i=0;i<roles.size();++i){
        auto& r=roles[i];if(!r.manager)continue;
        const auto& site=sites.sites[construction::field_slot(i)];
        const auto* c=live_citizen(w,r.manager);
        E reason=E::worker_missing;
        if(!c||!c->health){
            // Same-tick mortality owns the death; no inferred disappearance.
            bool dead=false;
            for(std::size_t j=w.archive_count;j>0;--j){
                const auto& d=w.archive[j-1];
                if(d.death_tick!=w.tick)break;
                if(d.citizen.id==r.manager){dead=true;break;}
            }
            if(!dead)return false;
            reason=E::death;
        }else if(site.stage!=construction::Stage::complete)reason=E::ruin;
        else if(!qualified(w,knowledge,*c))reason=E::qualification_lost;
        else {
            if(distance(*c,site)<=local_radius)r.last_near=w.tick;
            if(w.tick-r.last_near<absence_grace)continue;
            reason=E::absence;
        }
        if(r.vacancies>=r.assignments)return false;
        ++r.vacancies;record(w,sites,i,r,reason);
        r.manager=r.since=r.last_near=0;
    }
    return true;
}
}
