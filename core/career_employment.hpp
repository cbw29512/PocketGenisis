#pragma once
#include "career_selection.hpp"
#include "labor_demand.hpp"
#include "career_opportunity.hpp"

namespace genesis::career::employment {
// Explicit occupancy, not Purpose, skill, or a successful preference roll.
// Registry and local capacity are supplied by the authoritative work owner.
enum class Status : std::uint8_t { unassigned, training, employed, retired };
struct State {
    std::uint16_t role_id{};
    Status status{};
    std::uint64_t entered_tick{};
    ReviewStamp review{};
};
struct Slot {
    std::uint16_t role_id{};
    LaborDemand demand{}; // Units: individual qualified worker places.
    std::uint32_t training_capacity{}, trainees{};
    bool available{}; // Existing owner confirms that the role has not closed.
    // Legacy project owners already verify their live operational requirements.
    Opportunity technology{Opportunity::operational};
};
inline bool open_for_entry(const Slot& s) noexcept {
    return s.available&&s.technology==Opportunity::operational;
}
inline bool role_survives(const Slot& s) noexcept {
    // Preserve an established career if its operating technology is
    // temporarily unavailable. Legacy owners use operational + unavailable
    // to report a confirmed facility closure.
    if(s.technology==Opportunity::temporarily_blocked||
       s.technology==Opportunity::not_established)return true;
    return s.available&&s.technology!=Opportunity::permanently_closed;
}
struct Entry {
    std::uint64_t pixel_id{}, tick{};
    State before{}, after{};
};
inline bool valid(const State& state) noexcept {
    switch(state.status){
    case Status::unassigned:case Status::retired:return state.role_id==0;
    case Status::training:case Status::employed:return state.role_id!=0;
    }
    return false;
}
template<std::size_t N>
inline bool valid(const std::array<Slot,N>& slots) noexcept {
    for(std::size_t i=0;i<N;++i){
        const auto& s=slots[i];
        if(!s.role_id||(i&&slots[i-1].role_id>=s.role_id)||
           s.trainees>s.training_capacity||!career::valid(s.technology))return false;
    }
    return true;
}
template<std::size_t N>
inline std::size_t index(const std::array<Slot,N>& slots,std::uint16_t id) noexcept {
    for(std::size_t i=0;i<N;++i)if(slots[i].role_id==id)return i;
    return N;
}
template<std::size_t N>
inline std::array<selection::Option,N> options(
        const std::array<Slot,N>& slots,
        const std::array<selection::Option,N>& abilities,
        const State& state) noexcept {
    auto result=abilities;
    if(!valid(slots)||!valid(state))return {};
    for(std::size_t i=0;i<N;++i){
        const auto& s=slots[i];auto& o=result[i];
        if(o.role_id!=s.role_id)return {};
        o.demand=s.demand;
        // The caller's access/knowledge gate and real capacity must both pass.
        o.available=o.available&&open_for_entry(s)&&s.role_id!=state.role_id;
        o.training_available=o.training_available&&s.trainees<s.training_capacity;
        // A voluntary transfer never treats an unqualified trainee as labor.
        if(state.status==Status::employed&&!o.qualified)o.available=false;
    }
    return result;
}
// Single-owner transaction. The noexcept evidence callback reserves the
// durable entry before publishing the prepared, non-fallible state changes.
// Runtime persistence must implement this reservation contract.
template<std::size_t N,class Reserve>
inline bool admit(std::array<Slot,N>& slots,State& state,std::uint64_t pixel,
        std::uint64_t tick,std::uint64_t arrival,unsigned initial_age,std::uint64_t year,
        bool alive,bool can_seek,const std::array<selection::Option,N>& abilities,
        const personality_policy::Traits& traits,unsigned die,Reserve&& reserve) noexcept {
    static_assert(noexcept(reserve(Entry{})),"reservation must be noexcept");
    if(!alive||!can_seek||pixel<3||!year||tick<arrival||tick<state.entered_tick||
       (initial_age<18&&(tick-arrival)/year<18-initial_age)||
       !valid(state)||!valid(slots)||state.status==Status::training||
       state.status==Status::retired)return false;
    const auto offer=options(slots,abilities,state);
    const auto choice=selection::choose(offer,traits,true,true,die);
    if(!choice.valid)return false;
    const auto dest=index(slots,choice.role_id);
    if(dest==N)return false;
    const auto& target=slots[dest];
    const bool qualified=offer[dest].qualified;
    // Recheck capacity at commitment, not merely in the preference receipt.
    if(!open_for_entry(target)||target.demand.staffed>=target.demand.required||
       (!qualified&&target.trainees>=target.training_capacity))return false;
    const auto origin=index(slots,state.role_id);
    if(state.status==Status::employed&&
       (origin==N||!labor_demand::can_transfer(slots[origin].demand,target.demand,
                                               1,1,qualified)))return false;
    State next=state;
    next.role_id=choice.role_id;
    next.status=qualified?Status::employed:Status::training;
    next.entered_tick=tick;
    if(!reserve(Entry{pixel,tick,state,next}))return false;
    if(state.status==Status::employed)--slots[origin].demand.staffed;
    if(qualified)++slots[dest].demand.staffed;
    else ++slots[dest].trainees;
    state=next;
    return true;
}
}
