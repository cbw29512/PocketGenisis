#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "organic_pollution.hpp"
#include "manure_cargo.hpp"
#endif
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    cargo::Book cargoes{};
    pollution::Ledger pollution{};
    bool pollution_fault{}; // transient failure; never checkpointed
#endif
};
inline bool valid_inventory(const Store& s) noexcept {
    // Subtraction-based conservation avoids a wrapped sum accepting a
    // forged lifetime counter, even when the CRC is recomputed.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.pollution_fault||s.pollution.recovered>s.lost)return false;
    const auto net_lost=s.lost-s.pollution.recovered;
#else
    const auto net_lost=s.lost;
#endif
    if(s.applied>s.produced||net_lost>s.produced-s.applied)return false;
    const auto remaining=s.produced-s.applied-net_lost;
    return s.balance<=capacity&&s.carried[0]<=carry_capacity&&
           s.carried[1]<=carry_capacity&&s.produced==s.feed/2&&
 #if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
           !s.mortal_carried&&!s.carrier&&!s.carried[0]&&!s.carried[1]&&
           cargo::valid(s.cargoes,carry_capacity)&&remaining==std::uint64_t(s.balance)+cargo::total(s.cargoes);
#elif defined(PG_D1000_RESEARCH_PROBE)
           s.mortal_carried<=carry_capacity&&(!s.mortal_carried||s.carrier>=3)&&
           remaining==std::uint64_t(s.balance)+s.carried[0]+s.carried[1]+s.mortal_carried;
#else
           remaining==std::uint64_t(s.balance)+s.carried[0]+s.carried[1];
#endif
}
// The full spatial check is for canonical validation and persistence.
// Routine cargo reconciliation needs only the scalar conservation law.
inline bool valid(const Store& s) noexcept {
    return valid_inventory(s)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&pollution::valid(s.pollution,s.lost)
#endif
        ;
}
inline void record_feed(Store& s,unsigned fed) noexcept {
    s.feed+=fed;
    const auto made=s.feed/2-s.produced;
    s.produced+=made;
    const auto stored=std::min<std::uint64_t>(made,capacity-s.balance);
    s.balance+=stored;s.lost+=made-stored;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool record_local_feed(Store& s,unsigned fed,std::size_t tile) noexcept {
    if(s.pollution_fault||fed>UINT64_MAX-s.feed||s.produced!=s.feed/2||s.balance>capacity)return false;
    const auto made=(s.feed+fed)/2-s.produced;
    const auto discarded=made-std::min<std::uint64_t>(made,capacity-s.balance);
    if(discarded>UINT64_MAX-s.lost||!pollution::can_deposit(s.pollution,tile,discarded))return false;
    record_feed(s,fed);
    pollution::deposit_reserved(s.pollution,tile,discarded);
    return true;
}
#endif
inline bool collect(Store& s,unsigned owner) noexcept {
    if(owner>=s.carried.size()||s.carried[owner]||!s.balance) return false;
    const auto n=std::min<unsigned>(carry_capacity,s.balance);
    s.balance-=n;s.carried[owner]=static_cast<std::uint8_t>(n);return true;
}
}
