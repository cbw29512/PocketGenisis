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
    const auto& store=sites.sites[construction::store];
    if(store.stage!=construction::Stage::complete||store.tile>=w.tiles.size()||
       (sanctuary&&founder_policy::contains(*sanctuary,store.tile%width,store.tile/width)))return 0;
    const auto eligible=[&](std::uint64_t id,workplace_responsibility::Role role) noexcept {
        const auto* c=live_citizen(w,id);
        return c&&workplace_responsibility::qualified(w,knowledge,*c,role)&&
            !(sanctuary&&founder_policy::contains(*sanctuary,c->x,c->y));
    };
    const auto chair=farms.storekeeper.manager;
    if(!eligible(chair,workplace_responsibility::Role::storekeeper))return 0;
    for(unsigned i=0;i<farms.roles.size();++i){
        const auto& plot=sites.sites[construction::field_slot(i)];
        const auto manager=farms.roles[i].manager;
        if(plot.stage==construction::Stage::complete&&plot.tile<w.tiles.size()&&
           manager!=chair&&eligible(manager,workplace_responsibility::Role::farmer)){
            // Membership follows the existing persistent workplace lease.
            // Ordinary errands must not dissolve and re-form government.
            const auto d=std::abs(int(plot.tile%width)-int(store.tile%width))+
                         std::abs(int(plot.tile/width)-int(store.tile/width));
            if(unsigned(d)<=workplace_responsibility::local_radius)return chair;
        }
    }
    return 0;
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
    if(!farms.council.chair||!reserve.refilling||!reserve.target||
       reserve.balance>=reserve.target||field>=farms.roles.size()||
       farms.roles[field].manager!=c.id||c.id==farms.council.chair)return false;
    const auto& store=sites.sites[construction::store];
    const auto& plot=sites.sites[construction::field_slot(field)];
    if(store.stage!=construction::Stage::complete||plot.stage!=construction::Stage::complete||
       store.tile>=w.tiles.size()||plot.tile>=w.tiles.size()||
       !near(c,store)||!near(c,plot))return false;
    return task==agriculture::Task::harvest||
        (task==agriculture::Task::distribute&&
         farm_distribution::destination(w,sites,plot.tile)==int(store.tile));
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
