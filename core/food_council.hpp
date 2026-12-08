#pragma once
#include "farm_responsibility.hpp"

namespace genesis::food_council {
// Local cooperative institution, not sovereignty or a second population.
// The actual storekeeper convenes at least one nearby staffed field.
// No invented vote, recruitment, salary, new resources or military power.
inline constexpr unsigned version=1;
struct State {
    std::uint64_t chair{},since{},formed{},ended{},coordinated{};
    std::uint64_t last_tick{},last_actor{},last_chair{};
    unsigned last_field{},last_task{};
};
inline bool near(const Citizen& c,const construction::Site& site) noexcept {
    return workplace_responsibility::distance(c,site)<=workplace_responsibility::local_radius;
}
template<class Farms>
inline std::uint64_t eligible_chair(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto eligible=[&](std::uint64_t id,workplace_responsibility::Role role) noexcept {
        const auto* c=live_citizen(w,id);
        return c&&workplace_responsibility::qualified(w,knowledge,*c,role)&&
            !(sanctuary&&founder_policy::contains(*sanctuary,c->x,c->y));
    };
    std::uint64_t candidate=0;
    for(unsigned index=0;index<construction::store_count;++index){
        const auto& store=sites.sites[construction::store_slot(index)];
        if(store.stage!=construction::Stage::complete||
           !farm_distribution::accessible(w,store.tile)||
           (sanctuary&&founder_policy::contains(*sanctuary,store.tile%width,store.tile/width)))continue;
        const auto chair=index?farms.extra_storekeepers[index-1].manager:farms.storekeeper.manager;
        if(!eligible(chair,workplace_responsibility::Role::storekeeper))continue;
        for(unsigned i=0;i<farms.roles.size();++i){
            const auto& plot=sites.sites[construction::field_slot(i)];
            const auto manager=farms.roles[i].manager;
            if(plot.stage!=construction::Stage::complete||
               !farm_distribution::accessible(w,plot.tile)||manager==chair||
               !eligible(manager,workplace_responsibility::Role::farmer))continue;
            // Preserve a qualified incumbent rather than dissolving a
            // functioning local council when another store is staffed.
            const auto d=std::abs(int(plot.tile%width)-int(store.tile%width))+
                         std::abs(int(plot.tile/width)-int(store.tile/width));
            if(unsigned(d)>workplace_responsibility::local_radius)continue;
            if(chair==farms.council.chair)return chair;
            if(!candidate)candidate=chair;
        }
    }
    return candidate;
}
inline bool valid(const State& s,std::uint64_t tick) noexcept {
    if(s.ended>s.formed||s.formed-s.ended!=unsigned(bool(s.chair))||
       bool(s.chair)!=bool(s.since)||s.since>tick||s.last_tick>tick||
       (s.chair&&s.chair<3))return false;
    if(!s.coordinated)return !s.last_tick&&!s.last_actor&&!s.last_chair&&!s.last_field&&!s.last_task;
    return s.formed&&s.last_tick&&s.last_actor>=3&&s.last_chair>=3&&
        s.last_actor!=s.last_chair&&s.last_field<construction::field_count&&
        (s.last_task==unsigned(agriculture::Task::harvest)||
         s.last_task==unsigned(agriculture::Task::distribute));
}
template<class Farms>
inline bool reconcile(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    auto& s=farms.council;
    if(!valid(s,w.tick))return false;
    const auto next=eligible_chair(w,knowledge,sites,farms,sanctuary);
    if(next==s.chair)return true;
    if((s.chair&&s.ended==UINT64_MAX)||(next&&(!w.tick||s.formed==UINT64_MAX)))return false;
    if(s.chair)++s.ended;
    s.chair=next;s.since=next?w.tick:0;
    if(next)++s.formed;
    return valid(s,w.tick);
}
// Existing work admission still owns availability, actual paid inputs,
// one action, movement, and final task choice. Council only prioritizes
// its own field manager's nearby food output while the reserve needs it.
template<class Farms>
inline bool priority(const World& w,const construction::State& sites,
        const storage::State& reserve,const Farms& farms,const Citizen& c,
        unsigned field,agriculture::Task task) noexcept {
    if(!farms.council.chair||field>=farms.roles.size()||
       farms.roles[field].manager!=c.id||c.id==farms.council.chair)return false;
    const auto& plot=sites.sites[construction::field_slot(field)];
    if(plot.stage!=construction::Stage::complete||
       !farm_distribution::accessible(w,plot.tile)||!near(c,plot))return false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto manager=i?farms.extra_storekeepers[i-1].manager:farms.storekeeper.manager;
        if(manager!=farms.council.chair)continue;
        const auto& store=sites.sites[construction::store_slot(i)];
        const auto& stock=storage::local_state(reserve,i);
        if(!stock.refilling||!stock.target||stock.balance>=stock.target||
           store.stage!=construction::Stage::complete||
           !farm_distribution::accessible(w,store.tile)||!near(c,store))return false;
        return task==agriculture::Task::harvest||
            (task==agriculture::Task::distribute&&
             farm_distribution::destination(w,sites,plot.tile)==int(store.tile));
    }
    return false;
}
inline bool record(State& s,std::uint64_t tick,std::uint64_t actor,unsigned field,
                   agriculture::Task task) noexcept {
    if(!s.chair||s.coordinated==UINT64_MAX||tick<=s.last_tick||actor<3||
       actor==s.chair||field>=construction::field_count||
       (task!=agriculture::Task::harvest&&task!=agriculture::Task::distribute))return false;
    ++s.coordinated;s.last_tick=tick;s.last_actor=actor;s.last_chair=s.chair;
    s.last_field=field;s.last_task=unsigned(task);return true;
}
}
