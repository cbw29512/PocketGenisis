#pragma once
#include "multi_field.hpp"
namespace genesis::workplace_transfer {
using Role=workplace_responsibility::Role;
using Position=workplace_responsibility::Position;
struct Place {Position* position;unsigned slot;Role role;};
// This is a post-work review: Action::idle is a pre-admission condition,
// never a valid requirement after a completed paid action.
inline bool fit_after_work(const Citizen& c) noexcept {
    return c.health>=50&&c.hunger<12&&c.thirst<12&&!is_ill(c);
}
inline bool paid_here(const World& w,const discovery::State& knowledge,
        const construction::Site& site,const Citizen& c,Role role) noexcept {
    const auto deployed=career::opportunity({
        true,workplace_responsibility::qualified(w,knowledge,c,role),
        site.stage==construction::Stage::complete&&site.finished&&site.finished<=w.tick,
        site.tile==construction::location(c),!fit_after_work(c),false});
    return deployed==career::Opportunity::operational&&
        c.career_time.last_tick==w.tick&&c.career_time.last_role==unsigned(role);
}
inline Citizen* replacement(World& w,const discovery::State& knowledge,
        const construction::Site& site,const multi_field::State& farms,
        const Citizen& incumbent,Role role) noexcept {
    Citizen* best=nullptr;
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];
        if(c.id==incumbent.id||multi_field::has_primary(farms,c.id)||
           !paid_here(w,knowledge,site,c,role))continue;
        if(!best||c.id<best->id)best=&c;
    }
    return best;
}
// Shared paid succession stages the old position and its real successor.
// No extra work or appointment occurs until the caller commits both.
struct Succession {Position released{}, successor{};};
inline bool prepare_succession(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const Place& source,const Citizen& worker,const Citizen& helper,
        Succession& out) noexcept {
    out={};
    if(!source.position||source.slot>=sites.sites.size()||worker.id<3||helper.id<3||
       live_citizen(w,worker.id)!=&worker||live_citizen(w,helper.id)!=&helper||
       worker.id==helper.id||multi_field::has_primary(farms,helper.id))return false;
    const auto& p=*source.position;
    if(p.manager!=worker.id||p.vacancies>=p.assignments||p.assignments==UINT64_MAX||
       !paid_here(w,knowledge,sites.sites[source.slot],helper,source.role))return false;
    auto released=p;++released.vacancies;
    auto successor=released;successor.manager=helper.id;
    successor.since=successor.last_near=w.tick;successor.review={};++successor.assignments;
    out={released,successor};return true;
}
// Both appointments are staged before publishing either; no free paid time.
inline bool commit(World& w,const discovery::State& knowledge,
        const construction::State& sites,multi_field::State& farms,
        const Place& source,const Place& dest,Citizen& worker,Citizen& helper) noexcept {
    auto& a=*source.position;auto& b=*dest.position;
    const auto& to=sites.sites[dest.slot];
    Succession succession{};
    if(!career::position::sink||source.slot==dest.slot||source.role==dest.role||
       b.manager||b.assignments==UINT64_MAX||
       !prepare_succession(w,knowledge,sites,farms,source,worker,helper,succession)||
       !paid_here(w,knowledge,to,worker,dest.role))return false;
    auto jobs=worker.career_time,backup=helper.career_time;
    if(!career::work_time::appoint_occupation(jobs,unsigned(dest.role),w.tick)||
       !career::work_time::appoint_occupation(backup,unsigned(source.role),w.tick))return false;
    const auto& released=succession.released;
    const auto& next_source=succession.successor;
    auto next_dest=b;
    next_dest.manager=worker.id;next_dest.since=next_dest.last_near=w.tick;
    next_dest.review={};++next_dest.assignments;
    using E=career::position::Event;
    workplace_responsibility::record(w,sites,source.slot,released,source.role,E::transfer);
    workplace_responsibility::record(w,sites,source.slot,next_source,source.role,E::appointed);
    workplace_responsibility::record(w,sites,dest.slot,next_dest,dest.role,E::appointed);
    a=next_source;b=next_dest;worker.career_time=jobs;helper.career_time=backup;
    return true;
}
}
