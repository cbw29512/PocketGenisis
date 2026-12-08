#pragma once
#include "workplace_transfer.hpp"
namespace genesis::career_support {
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},actor{},site{},retired_since{};
    unsigned role{},balance{},target{},water{},chance{};
    bool reentry{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Offer {std::uint64_t site{};unsigned balance{},target{},water{};};
// Retirement needs a reachable staffed reserve with actual stock and
// freshwater. Ordinary survival continues to debit its existing owners.
inline Offer offer(const World& w,const discovery::State& k,const construction::State& sites,
        const multi_field::State& farms,const storage::State& reserve,const Citizen& c,
        bool entering) noexcept {
    if(c.x>=width||c.y>=height||!c.health)return {};
    const auto tile=construction::location(c);
    if(!farm_distribution::accessible(w,tile)||!w.tiles[tile].water)return {};
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& site=sites.sites[construction::store_slot(i)];
        const auto& local=storage::local_state(reserve,i);
        const auto& position=multi_field::store_position(farms,i);
        if(!site.started||site.started>=w.tick||!storage::reachable_at(w,site,c)||
           !position.manager||position.manager==c.id||
           !workplace_responsibility::valid(w,k,site,position,career::registry::Role::storekeeper)||
           !local.balance||!local.target||
           (entering&&(local.refilling||local.balance<local.target))||
           (!entering&&site.started!=c.career_time.support_site))continue;
        return {site.started,local.balance,local.target,w.tiles[tile].water};
    }
    return {};
}
// Candidate formula derived from existing age-55 boundary, health
// deficit and personality factor. Calibrate incidence after wiring.
inline unsigned chance(const Citizen& c,std::uint64_t tick) noexcept {
    const auto age=biological_age_years(c,tick);
    if(age<18||(age<55&&c.health>=50))return 0;
    const auto age_pressure=age>=55?career::scale-unsigned(54*career::scale/age):0u;
    const auto health_pressure=career::fraction_bps(100-c.health,100);
    const auto factor=personality_policy::factor(personality_policy::Intent::change_career,c.personality);
    return std::min(career::scale,std::max(age_pressure,health_pressure)*factor/100);
}
inline bool retire(World& w,const discovery::State& knowledge,const construction::State& sites,
        multi_field::State& farms,const workplace_transfer::Place& source,Citizen& c,Citizen& helper,
        const Offer& o,unsigned bps) noexcept {
    auto& p=*source.position;
    if(!sink||!career::position::sink||!o.site||!bps||p.manager!=c.id||
       p.vacancies>=p.assignments||p.assignments==UINT64_MAX||
       multi_field::has_primary(farms,helper.id)||helper.id==c.id||
       !workplace_transfer::paid_here(w,knowledge,sites.sites[source.slot],helper,source.role))return false;
    auto jobs=c.career_time,backup=helper.career_time;
    if(!career::work_time::retire(jobs,unsigned(source.role),w.tick,o.site)||
       !career::work_time::appoint_occupation(backup,unsigned(source.role),w.tick))return false;
    auto released=p;++released.vacancies;
    auto successor=released;successor.manager=helper.id;successor.since=successor.last_near=w.tick;
    successor.review={};++successor.assignments;
    workplace_responsibility::record(w,sites,source.slot,released,source.role,career::position::Event::retired);
    workplace_responsibility::record(w,sites,source.slot,successor,source.role,career::position::Event::appointed);
    sink(context,{w.tick,c.id,o.site,w.tick,unsigned(source.role),o.balance,o.target,o.water,bps,false});
    p=successor;c.career_time=jobs;helper.career_time=backup;return true;
}
// Support loss permits re-entry; only subsequent paid work assigns a job.
inline bool reconcile(World& w,const discovery::State& k,const construction::State& sites,
        const multi_field::State& farms,const storage::State& reserve) noexcept {
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];auto& b=c.career_time;
        if(!b.retired_since||offer(w,k,sites,farms,reserve,c,false).site)continue;
        if(!sink)return false;
        const auto stamp=b.retired_since,site=b.support_site;
        if(!career::work_time::resume(b))return false;
        sink(context,{w.tick,c.id,site,stamp,0,0,0,0,0,true});
    }
    return true;
}
}
