#pragma once
#include "../core/polity_hostility.hpp"
#include "../core/military_escalation.hpp"
#include "../core/integrated_world.hpp"
#include <stdexcept>

namespace genesis::lab::polity_hostility_cases {
inline void verify(const integrated::State& original){
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    auto copy=std::make_unique<integrated::State>(original);
    auto& w=copy->world;
    constexpr auto interval=local_conflict::runtime::interval;
    w.tick=(w.tick/interval+1)*interval;
    auto context=polity_hostility::capture(w,copy->knowledge,copy->sites,copy->farms,
        copy->residences,nullptr);
    check(context.tick==w.tick&&context.organizations[0]==1&&context.organizations[1]==7,
          "hostility requires actual independent governing identities");
    auto& state=copy->farms.hostility;
    local_conflict::EncounterReceipt row{};
    row.tick=w.tick;row.event=100;row.pair.actor=3;row.pair.other=5;
    row.before=100;row.after=90;row.damage=10;
    row.disposition=local_conflict::Disposition::non_escalating;
    check(!polity_hostility::record(state,context,row),"peace is not hostility");
    row.disposition=local_conflict::Disposition::injured;
    row.pair.other=4;
    check(!polity_hostility::record(state,context,row),"same polity is not hostile pair");
    row.pair.other=5;row.after=99;
    check(!polity_hostility::record(state,context,row),"inconsistent physical harm rejected");
    row.after=90;
    const auto index=food_barter::pair_index(0,1);
    check(polity_hostility::record(state,context,row)&&state[index].pulses==1&&
          state[index].actor_polity==1&&state[index].victim==5&&
          !polity_hostility::record(state,context,row)&&
          polity_hostility::valid(state,w.tick),"actual pair evidence deduplicated");
    w.tick+=interval;context.tick=w.tick;row.tick=w.tick;++row.event;
    check(polity_hostility::record(state,context,row)&&state[index].pulses==2,
          "second distinct violent pulse contributes evidence");
    // No supplied force means no war proposal, even with valid hostility.
    w.tick=(w.tick/ticks_per_year+1)*ticks_per_year;
    const auto no_force=military::escalation::assess(w,copy->knowledge,copy->sites,
        copy->farms,copy->residences,copy->military_equipment,0,1,nullptr);
    check(!no_force.eligible&&!no_force.accepted&&!no_force.severity,
          "no actual ready force means no escalation");
    constexpr auto gate=military::escalation::opportunity_faces;
    static_assert(gate(1,false)==0&&gate(2,false)==2&&gate(2,true)==1&&
                  gate(100,false)==10&&gate(100,true)==5);
    context.tick=w.tick;context.organizations[1]=w.tick-1;
    for(auto& member:context.members)if(member.affiliation.polity==7)
        member.affiliation.polity=context.organizations[1];
    row.tick=w.tick;++row.event;
    check(polity_hostility::record(state,context,row)&&state[index].pulses==1&&
          state[index].second==context.organizations[1],
          "new physical polity does not inherit old hostility");
}
}
