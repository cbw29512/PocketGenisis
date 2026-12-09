#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Political settlement requires unified laboratory profile"
#endif
#include "military_economic.hpp"

namespace genesis::military::political {
inline bool valid(const strategic::Book& proposals,const deployment::Book& paid,
        const consequences::Book& effects) noexcept {
    // A proposal alone can never create a post-conflict agreement.
    if(proposals.retired_peace.count>paid.retired_records.count||
       proposals.retired_peace.count>effects.retired_records.count)return false;
    std::size_t index=0;
    for(const auto& p:proposals.peace){
        while(index<paid.records.size()&&paid.records[index].decision<p.decision)++index;
        if(index>=paid.records.size()||index>=effects.records.size()||
           paid.records[index].decision!=p.decision||effects.records[index].decision!=p.decision||
           paid.records[index].tick!=p.tick)return false;
    }
    return true;
}
struct Policy {
    probability::BasisPoints initiator{},defender{};
    std::int64_t modifier_a{},modifier_b{};
    std::uint64_t duration{};
};
// Real current chairs independently decide on a bilateral ceasefire.
// The result is not implied by victory or the old military mandate.
template<class Farms>
inline bool review(strategic::Book& proposals,const deployment::Book& paid,
        const consequences::Book& effects,const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        std::size_t index,const Policy& policy,const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||!policy.duration||
       policy.duration>UINT64_MAX-w.tick||
       policy.initiator<10||policy.initiator>=probability::full||
       policy.defender<10||policy.defender>=probability::full||
       !strategic::valid(proposals,w.seed,w.tick,w.next_citizen_id)||
       !deployment::valid(paid,proposals,w.seed,w.tick,w.next_citizen_id)||
       !consequences::valid(effects,paid,w.seed)||!valid(proposals,paid,effects)||
       index>=effects.records.size())return false;
    const auto& event=paid.records[index];
    if(event.tick!=w.tick||(!proposals.peace.empty()&&
       proposals.peace.back().decision>=event.decision))return false;
    const auto* entry=strategic::entry(proposals,event.decision);
    if(!entry)return false;
    const auto& d=entry->decision;
    const auto source=entry->pair/strategic::offices,target=entry->pair%strategic::offices;
    const auto& a=food_council::at(farms,source);const auto& b=food_council::at(farms,target);
    const auto* first=live_citizen(w,a.chair);const auto* second=live_citizen(w,b.chair);
    if(!first||!second||a.store!=d.initiator||b.store!=d.defender||
       !polity::current_authority(w,knowledge,sites,farms,homes,*first,a.store,eden)||
       !polity::current_authority(w,knowledge,sites,farms,homes,*second,b.store,eden)||
       strategic::ceasefire(proposals,a.store,b.store,w.tick))return false;
    const auto chance_a=technology_effects::signed_exposure(true,
        technology_effects::Die::d1000,policy.initiator,policy.modifier_a);
    const auto chance_b=technology_effects::signed_exposure(true,
        technology_effects::Die::d1000,policy.defender,policy.modifier_b);
    if(!chance_a.effective_faces||chance_a.effective_faces>=1000||
       !chance_b.effective_faces||chance_b.effective_faces>=1000)return false;
    strategic::Peace p{event.decision,w.tick,policy.duration,0,
        {a.chair,a.since,a.formed,static_cast<std::uint16_t>(chance_a.effective_faces),0},
        {b.chair,b.since,b.formed,static_cast<std::uint16_t>(chance_b.effective_faces),0}};
    p.a.roll=static_cast<std::uint16_t>(strategic::peace_draw(w.seed,event.decision,a.store,p.a));
    p.b.roll=static_cast<std::uint16_t>(strategic::peace_draw(w.seed,event.decision,b.store,p.b));
    if(strategic::agrees(p.a)&&strategic::agrees(p.b))p.until=w.tick+p.duration;
    try{proposals.peace.push_back(p);return true;}catch(...){return false;}
}
}
