#pragma once
#include "polity_membership.hpp"
#include "local_conflict_runtime.hpp"
#include "polity_hostility_state.hpp"

namespace genesis::polity_hostility {
// Capture actual exclusive affiliation BEFORE the encounter phase can
// kill or move a participant. Only real current governments qualify.
struct Context {
    std::uint64_t tick{};
    std::array<std::uint64_t,construction::store_count> organizations{};
    polity::Census members{};
};
template<class Farms>
inline Context capture(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    Context out{};
    if(!w.tick||w.tick%local_conflict::runtime::interval)return out;
    out.tick=w.tick;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(!office.chair||!office.store)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(chair)out.organizations[i]=polity::authority_term(w,knowledge,sites,farms,
            homes,*chair,office.store,sanctuary).organization;
    }
    out.members=polity::census(w,sites,farms,homes);
    return out;
}
inline unsigned slot(const Context& c,std::uint64_t pixel) noexcept {
    for(const auto& member:c.members){
        if(!member.id)break;
        if(member.id!=pixel)continue;
        for(unsigned i=0;i<c.organizations.size();++i)
            if(c.organizations[i]&&c.organizations[i]==member.affiliation.polity)return i;
        break;
    }
    return construction::store_count;
}
// Called exclusively after successful completion of the existing physical
// encounter transaction. Receipt ownership remains with that phase. No
// hostility inferred from proximity, missed rolls, or peaceful contacts.
// Count at most one actual violent encounter per pair per pulse, avoiding
// duplicate ingestion or an unbounded list of individuals. The underlying
// encounter archive retains the detailed event.
inline bool record(State& state,const Context& c,
                   const local_conflict::EncounterReceipt& row) noexcept {
    using D=local_conflict::Disposition;
    if(!c.tick||row.tick!=c.tick||!row.event||!row.damage||
       row.damage>row.before||row.after!=row.before-row.damage||
       (row.disposition!=D::injured&&row.disposition!=D::fatal)||
       (row.disposition==D::fatal)!=(!row.after)||
       row.pair.actor<3||row.pair.other<3||row.pair.actor==row.pair.other)return false;
    const auto a=slot(c,row.pair.actor),b=slot(c,row.pair.other);
    const auto index=food_barter::pair_index(a,b);
    if(index>=state.size())return false;
    const auto first=c.organizations[std::min(a,b)],second=c.organizations[std::max(a,b)];
    if(!first||!second||first==second)return false;
    auto& e=state[index];
    if(e.tick>=c.tick)return false;
    // A long peaceful interval breaks the current escalation window.
    const auto previous=e.first==first&&e.second==second&&
        c.tick-e.tick<=ticks_per_year?e.pulses:0;
    if(previous==UINT64_MAX)return false;
    e={first,second,previous+1,c.tick,row.event,row.pair.actor,row.pair.other,c.organizations[a]};
    return true;
}
inline void consume_completed(State& state,const Context& context,
                              const local_conflict::Phase& phase) noexcept {
    if(!context.tick||phase.last_tick!=context.tick||phase.size>phase.receipts.size())return;
    for(std::size_t i=0;i<phase.size;++i)(void)record(state,context,phase.receipts[i]);
}
}
