#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace genesis::manure {
// Organic byproduct, not edible stock. Two consumed feed units produce
// one manure unit; the cumulative feed counter retains odd remainders.
inline constexpr unsigned capacity=64,carry_capacity=4,nutrient_value=4;
struct Store {
    std::uint16_t balance{};
    std::array<std::uint8_t,2> carried{};
#ifdef PG_D1000_RESEARCH_PROBE
    // One mortal load. Founder slots stay the production pair.
    std::uint8_t mortal_carried{};
    std::uint64_t carrier{};
#endif
    std::uint64_t feed{},produced{},applied{},lost{};
};
inline bool valid(const Store& s) noexcept {
    // Subtraction-based conservation avoids a wrapped sum accepting a
    // forged lifetime counter, even when the CRC is recomputed.
    if(s.applied>s.produced||s.lost>s.produced-s.applied)return false;
    const auto remaining=s.produced-s.applied-s.lost;
    return s.balance<=capacity&&s.carried[0]<=carry_capacity&&
           s.carried[1]<=carry_capacity&&s.produced==s.feed/2&&
#ifdef PG_D1000_RESEARCH_PROBE
           s.mortal_carried<=carry_capacity&&(!s.mortal_carried||s.carrier>=3)&&
           remaining==std::uint64_t(s.balance)+s.carried[0]+s.carried[1]+s.mortal_carried;
#else
           remaining==std::uint64_t(s.balance)+s.carried[0]+s.carried[1];
#endif
}
inline void record_feed(Store& s,unsigned fed) noexcept {
    s.feed+=fed;
    const auto made=s.feed/2-s.produced;
    s.produced+=made;
    const auto stored=std::min<std::uint64_t>(made,capacity-s.balance);
    s.balance+=stored;s.lost+=made-stored;
}
inline bool collect(Store& s,unsigned owner) noexcept {
    if(owner>=s.carried.size()||s.carried[owner]||!s.balance) return false;
    const auto n=std::min<unsigned>(carry_capacity,s.balance);
    s.balance-=n;s.carried[owner]=static_cast<std::uint8_t>(n);return true;
}
}
