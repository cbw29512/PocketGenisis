#pragma once
#include "food_barter.hpp"

namespace genesis::polity_hostility {
// A bounded current-pair evidence window, not an independent diplomatic
// simulation or historical archive. Slot reuse must not inherit hostility.
inline constexpr unsigned version=1;
struct Incident {
    std::uint64_t first{},second{},pulses{},tick{},event{};
    std::uint64_t actor{},victim{},actor_polity{};
};
using State=std::array<Incident,food_barter::pair_count>;
inline bool valid(const State& state,std::uint64_t tick) noexcept {
    for(const auto& e:state){
        if(!e.pulses){
            if(e.first||e.second||e.tick||e.event||e.actor||e.victim||e.actor_polity)return false;
            continue;
        }
        if(!e.first||!e.second||e.first==e.second||e.first>e.tick||e.second>e.tick||
           !e.tick||e.tick>tick||e.pulses>e.tick||!e.event||
           e.actor<3||e.victim<3||e.actor==e.victim||
           (e.actor_polity!=e.first&&e.actor_polity!=e.second))return false;
    }
    return true;
}
inline constexpr std::size_t wire_bytes=food_barter::pair_count*8*8;
}
