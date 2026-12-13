#pragma once
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace genesis::pollution {
// Abstract organic waste units, not a chemical concentration. Spatial
// burden is separate from edible food, potable water and soil fertility.
inline constexpr unsigned version=1;
struct Ledger {
    std::array<std::uint64_t,std::size_t(width)*height> burden{};
    std::uint64_t recovered{};
};
// Optional host evidence hook. One sequence follows the actual owner,
// including draws before late recovery or new organic deposits.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned evidence_version=5;
#else
inline constexpr unsigned evidence_version=3;
#endif
enum class Event : unsigned { deposit=1,recovery=2,drink=3,gather=4,carried_drink=5,relocate=6 };
struct Receipt {
    Event event{};
    unsigned tile{};
    std::uint64_t before{},after{},actor{};
    unsigned water_before{},water_after{};
    std::uint64_t provider{};
    bool selected{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    unsigned water_finder_level{};
    unsigned destination_plus_one{},waste_handler_level{};
    std::uint64_t destination_before{},destination_after{};
#endif
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink evidence_sink=nullptr;
inline void* evidence_context=nullptr;
inline const Ledger* evidence_owner=nullptr;
inline void observe(const Ledger& s,const Receipt& r) noexcept {
    if(evidence_sink&&evidence_owner==&s)evidence_sink(evidence_context,r);
}
inline bool valid(const Ledger& s,std::uint64_t discarded) noexcept {
    if(s.recovered>discarded)return false;
    auto remaining=discarded-s.recovered;
    for(auto n:s.burden){
        if(n>remaining)return false;
        remaining-=n;
    }
    return remaining==0;
}
inline bool can_deposit(const Ledger& s,std::size_t tile,std::uint64_t n) noexcept {
    return tile<s.burden.size()&&n<=UINT64_MAX-s.burden[tile];
}
inline void deposit_reserved(Ledger& s,std::size_t tile,std::uint64_t n) noexcept {
    const auto before=s.burden[tile];
    s.burden[tile]+=n;
    if(n)observe(s,{Event::deposit,unsigned(tile),before,s.burden[tile]});
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Separated waste remains real spatial stock. One local paid action moves
// one unit into bounded, non-water disposal land; no invented recovery.
inline constexpr unsigned disposal_capacity=32;
inline bool relocate(Ledger& s,unsigned from,unsigned to,std::uint64_t actor,unsigned level) noexcept {
    if(from>=s.burden.size()||to>=s.burden.size()||from==to||actor<3||level<1||level>5||
       !s.burden[from]||s.burden[to]>=disposal_capacity||
       std::abs(int(from%width)-int(to%width))+std::abs(int(from/width)-int(to/width))!=1)return false;
    const auto before=s.burden[from],destination=s.burden[to];
    --s.burden[from];++s.burden[to];
    observe(s,{Event::relocate,from,before,before-1,actor,0,0,0,false,0,
               to+1,level,destination,destination+1});
    return true;
}
#endif
inline unsigned recover(Ledger& s,std::size_t tile,unsigned limit) noexcept {
    if(tile>=s.burden.size())return 0;
    const auto n=std::min<std::uint64_t>(s.burden[tile],limit);
    if(n>UINT64_MAX-s.recovered)return 0;
    const auto before=s.burden[tile];
    s.burden[tile]-=n;s.recovered+=n;
    if(n)observe(s,{Event::recovery,unsigned(tile),before,s.burden[tile]});
    return static_cast<unsigned>(n);
}
}
