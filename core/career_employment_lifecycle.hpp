#pragma once
#include "career_employment.hpp"

namespace genesis::career::employment {
// Completion needs actual qualification evidence supplied by the work owner,
// never elapsed calendar time alone. A trainee may wait for a real opening.
template<std::size_t N,class Reserve>
inline bool complete_training(std::array<Slot,N>& slots,State& state,
        std::uint64_t pixel,std::uint64_t tick,bool alive,bool qualified,
        Reserve&& reserve) noexcept {
    static_assert(noexcept(reserve(Entry{})),"reservation must be noexcept");
    if(pixel<3||!alive||!qualified||!valid(state)||!valid(slots)||
       state.status!=Status::training||tick<state.entered_tick)return false;
    const auto i=index(slots,state.role_id);
    if(i==N)return false;
    auto& slot=slots[i];
    if(!open_for_entry(slot)||!slot.trainees||slot.demand.staffed>=slot.demand.required)
        return false;
    auto next=state;next.status=Status::employed;next.entered_tick=tick;
    if(!reserve(Entry{pixel,tick,state,next}))return false;
    --slot.trainees;++slot.demand.staffed;state=next;return true;
}

enum class ExitReason : std::uint8_t { death, displacement, retirement };
// Authoritative lifecycle owner supplies real death, permanent loss of role,
// or approved retirement. Temporary blocked work is not displacement.
template<std::size_t N,class Reserve>
inline bool leave(std::array<Slot,N>& slots,State& state,std::uint64_t pixel,
        std::uint64_t tick,ExitReason reason,bool alive,bool approved_retirement,
        Reserve&& reserve) noexcept {
    static_assert(noexcept(reserve(Entry{})),"reservation must be noexcept");
    if(pixel<3||!valid(state)||!valid(slots)||tick<state.entered_tick||
       (state.status!=Status::employed&&state.status!=Status::training))return false;
    const auto i=index(slots,state.role_id);
    if(i==N)return false;
    auto& slot=slots[i];
    switch(reason){
    case ExitReason::death:if(alive)return false;break;
    case ExitReason::displacement:if(!alive||role_survives(slot))return false;break;
    case ExitReason::retirement:
        if(!alive||!approved_retirement||state.status!=Status::employed)return false;
        break;
    default:return false;
    }
    auto& occupied=state.status==Status::employed?slot.demand.staffed:slot.trainees;
    if(!occupied)return false;
    auto next=state;next.role_id=0;next.entered_tick=tick;
    next.status=reason==ExitReason::retirement?Status::retired:Status::unassigned;
    if(!reserve(Entry{pixel,tick,state,next}))return false;
    --occupied;state=next;return true;
}
}
