#pragma once
#include "rng.hpp"
#include <array>
#include <cstdint>
#include <limits>

namespace genesis::natural_balance_mortality {
// Candidate only: conditional probability at the birthday ending a year.
// Fixed normal spread of seven years, rounded to parts per billion offline.
// The caller must derive typical_age from actual accessible longevity technology,
// never from calendar year, population count, or an observer setting.
inline constexpr std::uint32_t scale=1000000000u;
// Disposable primitive experiment only; no production technology mapping.
inline constexpr unsigned primitive_lab_median=45;
// Years of biological aging change, supplied by actual operating capability
// and attributable chronic exposure. Neither is derived from calendar time.
// Other cause-specific protection (e.g. fewer infections) is not included.
struct LongevityEffects {unsigned gain_years{},loss_years{};};
inline constexpr unsigned effective_median(LongevityEffects effects={}) noexcept {
    const std::uint64_t raised=std::uint64_t(primitive_lab_median)+effects.gain_years;
    if(raised<=effects.loss_years)return 1; // never disable mortal aging
    const auto net=raised-effects.loss_years;
    constexpr auto maximum=std::numeric_limits<unsigned>::max();
    return net>maximum?maximum:static_cast<unsigned>(net);
}
// Offsets are years relative to the median, not absolute ages.
inline constexpr std::uint64_t lower_tail_years=40, upper_tail_years=60;
inline constexpr std::array<std::uint32_t,lower_tail_years+upper_tail_years+1> annual{{
3,7,16,34,73,151,309,617,1209,2321,
4365,8043,14521,25690,44532,75638,125886,205300,328084,513790,
788533,1186111,1748860,2528026,3583430,4982276,6797022,9102364,11971562,15472433,
19663456,24590404,30283881,36757984,44010158,52022140,60761778,70185449,80240757,90869269,
102009070,113596994,125570472,137868971,150435033,163214983,176159338,189222983,202365183,215549451,
228743345,241918200,255048837,268113258,281092343,293969563,306730701,319363603,331857942,344205008,
356397521,368429454,380295888,391992876,403517321,414866875,426039841,437035095,447852015,458490412,
468950479,479232740,489338006,499267340,509022020,518603509,528013434,537253557,546325758,555232018,
563974398,572555033,580976112,589239873,597348590,605304564,613110118,620767590,628279326,635647672,
642874978,649963584,656915824,663734017,670420470,676977471,683407289,689712172,695894345,701956010,
707899341
}};
// Reject a corrupt or nonmonotone table at compile time.
inline constexpr bool valid_table() noexcept {
    for(std::size_t i=0;i<annual.size();++i){
        if(annual[i]>=scale||(i&&annual[i]<annual[i-1]))return false;
    }
    return true;
}
static_assert(valid_table(),"Mortality risk must be monotone and never certain");
// Zero below the representable lower tail; upper tail retains a nonzero
// survival chance at every age. No age cap, floating point or allocation.
inline constexpr std::uint32_t risk(std::uint64_t age,unsigned typical_age) noexcept {
    if(age==0 || typical_age==0)return 0;
    if(age<typical_age){
        const auto gap=typical_age-age;
        return gap>lower_tail_years?0:annual[lower_tail_years-gap];
    }
    const auto gap=age-typical_age;
    return annual[lower_tail_years+(gap>upper_tail_years?upper_tail_years:gap)];
}
// Preserve deterministic birthday checks without touching shared streams.
inline std::uint32_t roll(std::uint64_t seed,std::uint64_t id,std::uint64_t age) noexcept {
    Rng identity{seed^UINT64_C(0x53454e42414c3031)};
    Rng person{identity.next()^id};
    Rng birthday{person.next()^age};
    std::uint32_t value{};birthday.bounded(scale,value);return value;
}
inline bool due(std::uint64_t seed,std::uint64_t id,std::uint64_t birth_tick,
                std::uint64_t tick,std::uint64_t ticks_per_year,
                unsigned typical_age,bool alive,unsigned initial_age=0) noexcept {
    if(id<=2||!alive||tick<=birth_tick||!ticks_per_year||!typical_age)return false;
    const auto elapsed=tick-birth_tick;
    if(elapsed%ticks_per_year)return false;
    const auto age=elapsed/ticks_per_year+initial_age;
    // A zero hazard cannot kill; skip the isolated RNG work in that case.
    const auto probability=risk(age,typical_age);
    return probability!=0&&roll(seed,id,age)<probability;
}
}
