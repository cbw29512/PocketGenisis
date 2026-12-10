#pragma once
#include "military_war_transaction.hpp"

namespace genesis::military::war {
// Evaluate the actual political candidates only at the existing annual
// review boundary. Select the oldest admitted incident first; a stable
// pair index breaks ties. One resolution per review is a provisional
// bounded scheduling policy, not an additional random gate.
template<class Reserve>
inline Status schedule(World& w,const discovery::State& knowledge,
        const construction::State& sites,multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,hides::Store& materials,
        injury::runtime::Registry& wounds,const founder_policy::Sanctuary* sanctuary,
        Scratch* scratch,const Reserve& reserve) noexcept {
    if(!w.tick||w.tick%ticks_per_year)return Status::no_war;
    unsigned first=construction::store_count,second=first;
    std::uint64_t oldest=UINT64_MAX;
    for(unsigned a=0;a<construction::store_count;++a)
        for(unsigned b=a+1;b<construction::store_count;++b){
            const auto& incident=farms.hostility[food_barter::pair_index(a,b)];
            if(incident.pulses<escalation::minimum_pulses||incident.tick>=w.tick||
               w.tick-incident.tick>ticks_per_year||incident.event>=oldest)continue;
            const auto proposal=escalation::assess(w,knowledge,sites,farms,homes,stock,a,b,sanctuary);
            if(!proposal.accepted)continue;
            oldest=incident.event;first=a;second=b;
        }
    if(first==construction::store_count)return Status::no_war;
    if(!scratch)return Status::failed;
    return execute(w,knowledge,sites,farms,homes,stock,materials,wounds,first,second,sanctuary,*scratch,reserve);
}
}
