#pragma once
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cstdint>

namespace genesis::pollution {
// Abstract organic waste units, not a chemical concentration. Spatial
// burden is separate from edible food, potable water and soil fertility.
inline constexpr unsigned version=1;
struct Ledger {
    std::array<std::uint64_t,std::size_t(width)*height> burden{};
    std::uint64_t recovered{};
};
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
    s.burden[tile]+=n;
}
inline unsigned recover(Ledger& s,std::size_t tile,unsigned limit) noexcept {
    if(tile>=s.burden.size())return 0;
    const auto n=std::min<std::uint64_t>(s.burden[tile],limit);
    if(n>UINT64_MAX-s.recovered)return 0;
    s.burden[tile]-=n;s.recovered+=n;
    return static_cast<unsigned>(n);
}
}
