#pragma once
#include "rng.hpp"
#include <array>
#include <cstdint>

namespace genesis::age_fertility {
// Relative conception multiplier in basis points, not absolute pregnancy odds.
// Fixed provisional anchors for the abstract two-parent biological model.
inline constexpr unsigned scale=10000;
struct Anchor {unsigned age,bps;};
inline constexpr std::array<Anchor,9> curve{{
    {18,8000},{20,9500},{25,10000},{30,9000},{35,6500},
    {40,3500},{45,1000},{50,100},{55,0}
}};
inline constexpr unsigned relative(std::uint64_t age) noexcept {
    if(age<curve.front().age||age>=curve.back().age)return 0;
    for(std::size_t i=1;i<curve.size();++i){
        const auto a=curve[i-1],b=curve[i];
        if(age<=b.age){
            // Interpolate in basis points: ages 51..54 retain nonzero odds.
            const auto elapsed=static_cast<unsigned>(age-a.age);
            return (a.bps*(b.age-a.age-elapsed)+b.bps*elapsed)/(b.age-a.age);
        }
    }
    return 0;
}
inline constexpr unsigned for_parent(std::uint64_t id,std::uint64_t birth,
        std::uint64_t tick,std::uint64_t year) noexcept {
    if(id==1||id==2)return scale; // founders never biologically age
    if(id<3||!year||tick<birth)return 0;
    return relative((tick-birth)/year);
}
inline constexpr unsigned pair(unsigned a,unsigned b) noexcept {
    // The limiting partner sets pair fertility; don't multiply the same
    // abstract reproductive limitation twice.
    return a<b?a:b;
}
inline bool passes(std::uint64_t seed,std::uint64_t tick,std::uint64_t a,
        std::uint64_t b,unsigned multiplier) noexcept {
    if(!multiplier)return false;
    if(multiplier>=scale)return true;
    if(a>b){const auto t=a;a=b;b=t;}
    // Separate deterministic stream: peak-fertility pairs retain exactly
    // the existing conception RNG behavior; no mutable state to serialize.
    Rng domain{seed^UINT64_C(0x46455254494c3031)};
    Rng first{domain.next()^a};
    Rng second{first.next()^b};
    Rng opportunity{second.next()^tick};
    std::uint32_t roll{};opportunity.bounded(scale,roll);
    return roll<multiplier;
}
}
