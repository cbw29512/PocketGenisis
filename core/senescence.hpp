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
// Candidate age-relative curve: D1000 annual death faces, not lifetime odds.
// Provisional shape informed by age-specific life tables and subsistence
// adult longevity, not a measured cause-specific prehistoric death rate.
inline constexpr unsigned primitive_onset=45;
inline constexpr std::array<Anchor,13> threshold_curve{{
    {0,2},{5,4},{10,8},{15,15},{20,30},{25,60},{30,100},
    {35,160},{40,250},{45,380},{50,500},{55,700},{65,999}
}};
inline constexpr std::uint64_t effective_onset(unsigned gain=0,unsigned loss=0) noexcept {
    // Adverse conditions can reverse earned improvements but cannot
    // classify a young adult's death as old age. Other hazards still apply.
    return std::uint64_t(primitive_onset)+(gain>loss?gain-loss:0);
}
inline constexpr unsigned threshold_risk(std::uint64_t age,
        unsigned gain=0,unsigned loss=0) noexcept {
    const auto onset=effective_onset(gain,loss);
    if(age<onset)return 0;
    const auto elapsed=age-onset;
    if(elapsed>=threshold_curve.back().age)return threshold_curve.back().risk;
    for(std::size_t i=1;i<threshold_curve.size();++i){
        const auto a=threshold_curve[i-1],b=threshold_curve[i];
        if(elapsed<=b.age)return a.risk+unsigned(elapsed-a.age)*(b.risk-a.risk)/(b.age-a.age);
    }
    return threshold_curve.back().risk;
}
// Domain separation keeps age checks independent of reproduction, weather,
// naming, diseases and all other authoritative RNG streams.
inline std::uint32_t roll(std::uint64_t seed,std::uint64_t id,std::uint64_t age) noexcept {
    Rng identity{seed^UINT64_C(0x53454e4553434531)};
    Rng person{identity.next()^id};
    Rng annual{person.next()^age};
    std::uint32_t value{};annual.bounded(1000,value);return value;
}
inline bool birthday_due(std::uint64_t seed,const Citizen& c,std::uint64_t tick,
        unsigned (*chance)(std::uint64_t,unsigned,unsigned) noexcept,
        unsigned gain=0,unsigned loss=0) noexcept {
    if(c.id<=2||tick<=c.birth_tick||!c.health)return false;
    if((tick-c.birth_tick)%ticks_per_year)return false;
    const auto age=biological_age_years(c,tick);
    const auto probability=chance(age,gain,loss);
    return probability&&roll(seed,c.id,age)<probability;
}
inline bool threshold_due(std::uint64_t seed,const Citizen& c,std::uint64_t tick,
        unsigned gain=0,unsigned loss=0) noexcept {
    return birthday_due(seed,c,tick,threshold_risk,gain,loss);
}
inline bool due(std::uint64_t seed,const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id<=2||tick<=c.birth_tick||!c.health)return false;
    const auto elapsed=tick-c.birth_tick;
    if(elapsed%ticks_per_year)return false;
    const auto age=biological_age_years(c,tick);
    const auto probability=risk(age);
    return probability&&roll(seed,c.id,age)<probability;
}
}
