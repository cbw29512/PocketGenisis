#pragma once
#include "world.hpp"
namespace genesis::senescence {
// Conditional annual old-age death risk in thousandths. Interpolate
// between calibrated anchors with integer arithmetic for portable replay.
struct Anchor {unsigned age,risk;};
inline constexpr std::array<Anchor,11> curve{{
    {40,2},{50,5},{60,12},{70,25},{80,70},{90,200},
    {100,400},{110,700},{115,900},{120,999},{121,999}
}};
inline constexpr unsigned risk(std::uint64_t age) noexcept {
    if(age<curve.front().age)return 0;
    if(age>=120)return 999;
    for(unsigned i=1;i<curve.size();++i){
        const auto a=curve[i-1],b=curve[i];
        if(age<=b.age)return a.risk+unsigned(age-a.age)*(b.risk-a.risk)/(b.age-a.age);
    }
    return 999;
}
// Domain separation keeps age checks independent of reproduction, weather,
// naming, diseases and all other authoritative RNG streams.
inline std::uint32_t roll(std::uint64_t seed,std::uint64_t id,std::uint64_t age) noexcept {
    Rng identity{seed^UINT64_C(0x53454e4553434531)};
    Rng person{identity.next()^id};
    Rng annual{person.next()^age};
    std::uint32_t value{};annual.bounded(1000,value);return value;
}
inline bool due(std::uint64_t seed,const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id<=2||tick<=c.birth_tick||!c.health)return false;
    const auto elapsed=tick-c.birth_tick;
    // The curve is zero below its first anchor. Skip costly wide integer
    // remainder for the young population; no random draws or outcomes change.
    if(elapsed<std::uint64_t{curve.front().age}*ticks_per_year||elapsed%ticks_per_year)return false;
    const auto age=elapsed/ticks_per_year;
    const auto probability=risk(age);
    return probability&&roll(seed,c.id,age)<probability;
}
}
