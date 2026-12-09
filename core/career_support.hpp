#pragma once
#include "workplace_transfer.hpp"
namespace genesis::career_support {
inline constexpr unsigned version=4;
struct Receipt {
    std::uint64_t tick{},actor{},site{},retired_since{};
    unsigned role{},balance{},target{},water{},chance{};
    bool reentry{},independent{};
    std::uint64_t window_since{},withdrawn_start{},withdrawn_now{},manager{};
    unsigned transition{}; // 1: support window opens; 2: closes
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Offer {std::uint64_t site{};unsigned balance{},target{},water{};
    std::uint64_t window_since{},withdrawn_start{},withdrawn_now{},manager{};};
// Observe sustained real reserve service, never create food or labor.
// Use the already established reserve survey interval; stock may fluctuate
// within that interval, but an empty or unstaffed store resets the window.
inline bool observe(const World& w,const discovery::State& k,const construction::State& sites,
        multi_field::State& farms,const storage::State& reserve) noexcept {
    for(unsigned i=0;i<construction::store_count;++i){
        auto& window=farms.support_windows[i];
        const auto& site=sites.sites[construction::store_slot(i)];
        const auto& local=storage::local_state(reserve,i);
        const auto& position=multi_field::store_position(farms,i);
        const auto close=[&]() noexcept {
            if(!window.site)return true;
            if(!sink)return false;
            sink(context,{w.tick,window.manager,window.site,0,0,0,0,0,0,false,false,
                          window.since,window.withdrawn_at_start,local.withdrawn,window.manager,2});
            window={};return true;
        };
        if(!w.tick||site.stage!=construction::Stage::complete||!site.started||
           !position.manager||!local.balance||!local.target||
           !farm_distribution::accessible(w,site.tile)||
           !workplace_responsibility::valid(w,k,site,position,career::registry::Role::storekeeper)){
            if(!close())return false;
            continue;
        }
        if(window.site!=site.started||window.manager!=position.manager){
            if(!close()||!sink)return false;
            window={site.started,position.manager,w.tick,local.withdrawn};
            sink(context,{w.tick,window.manager,window.site,0,0,local.balance,local.target,0,0,false,false,
                          window.since,window.withdrawn_at_start,local.withdrawn,window.manager,1});
        }
    }
    return true;
}
inline bool valid_windows(const World& w,const construction::State& sites,
        const multi_field::State& farms,const storage::State& reserve) noexcept {
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& window=farms.support_windows[i];
        if(!window.site)continue;
        const auto& site=sites.sites[construction::store_slot(i)];
        const auto& local=storage::local_state(reserve,i);
        const auto& position=multi_field::store_position(farms,i);
        if(window.since>w.tick||site.stage!=construction::Stage::complete||
           site.started!=window.site||site.finished>window.since||
           position.manager!=window.manager||position.since>window.since||
           !local.balance||!local.target||window.withdrawn_at_start>local.withdrawn)return false;
    }
    return true;
}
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
        const auto& window=farms.support_windows[i];
        if(!site.started||site.started>=w.tick||!storage::reachable_at(w,site,c)||
           !position.manager||position.manager==c.id||
           !workplace_responsibility::valid(w,k,site,position,career::registry::Role::storekeeper)||
           !local.balance||!local.target||
           (entering&&(local.refilling||local.balance<local.target||
              window.site!=site.started||window.manager!=position.manager||!window.since||
              window.since>w.tick||w.tick-window.since<storage::goal::survey_interval||
              local.withdrawn<=window.withdrawn_at_start))||
           (!entering&&site.started!=c.career_time.support_site))continue;
        return {site.started,local.balance,local.target,w.tiles[tile].water,
                window.since,window.withdrawn_at_start,local.withdrawn,position.manager};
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
    // Eligible retirement is never certain. Preserve native legacy
    // precision until its separate dice reconciliation, cap at a D1000 face.
    return std::min(career::scale-career::scale/1000,std::max(age_pressure,health_pressure)*factor/100);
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
    sink(context,{w.tick,c.id,o.site,w.tick,unsigned(source.role),o.balance,o.target,o.water,bps,false,false,o.window_since,o.withdrawn_start,o.withdrawn_now,o.manager});
    p=successor;c.career_time=jobs;helper.career_time=backup;return true;
}
// Independent paid professions have no exclusive site vacancy to release.
// Do not retire an active project owner or a current site incumbent here.
inline bool review_independent(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const storage::State& reserve,const infrastructure::Responsibilities* shelters,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];auto& b=c.career_time;
        if(!b.occupation||b.retired_since||!founder_policy::may_work(c,w.tick)||
           (w.tick-c.birth_tick)%ticks_per_year||
           multi_field::has_primary(farms,c.id)||construction::project_for(sites,c.id)>=0||
           discovery::is_researcher(knowledge,c.id)||
           (sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y)))continue;
        bool responsible=false;
        if(shelters)for(const auto& p:*shelters)if(p.manager==c.id){responsible=true;break;}
        if(responsible)continue;
        const auto bps=chance(c,w.tick);
        if(!bps)continue;
        const auto support=offer(w,knowledge,sites,farms,reserve,c,true);
        if(!support.site)continue;
        career::Context ctx{};
        ctx.current_rank=career::paid_rank(b.ticks[career::work_time::index(b.occupation)],ticks_per_year);
        ctx.support_available=true;ctx.retirement_chance_bps=bps;
        ctx.early_withdrawal_eligible=c.health<50;
        career::ReviewStamp stamp{};
        unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        initial_age=c.initial_age_years;
#endif
        const auto factor=personality_policy::factor(personality_policy::Intent::change_career,c.personality);
        if(career::review_with_origin(w.seed,c.id,c.birth_tick,initial_age,w.tick,ticks_per_year,
              stamp,ctx,55,factor)!=career::Decision::retire)continue;
        const auto role=b.occupation;
        auto next=b;
        if(!sink||!career::work_time::retire(next,role,w.tick,support.site))return false;
        sink(context,{w.tick,c.id,support.site,w.tick,role,support.balance,support.target,
                      support.water,bps,false,true,support.window_since,support.withdrawn_start,support.withdrawn_now,support.manager});
        b=next;
    }
    return true;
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
