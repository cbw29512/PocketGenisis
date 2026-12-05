#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace genesis::reproductive_context {
// Pure calibration candidate. The existing Citizen reproductive_drive is
// the only persistent motivation meter; all inputs below are projections.
struct Context {
    unsigned age_years{},health{},hunger{},thirst{},fatigue{};
    unsigned food_security{},water_security{},safety{},care_pressure{};
    bool adult{},immediate_danger{},evidence_complete{};
    // Copy the existing six traits in their canonical order; no new saved trait.
    std::array<std::uint8_t,6> personality{{50,50,50,50,50,50}};
};
struct Assessment {
    bool valid{};
    unsigned survival_pressure{},opportunity{},age_motivation{},personality_percent{},target{};
};
inline constexpr unsigned version=2, rise_per_pulse=8, fall_per_pulse=16;
inline constexpr unsigned minimum_faces=0, maximum_faces=950;
// Behavioral motivation, distinct from the existing biological fertility
// curve. Provisional adult age anchors, not medical estimates.
inline constexpr unsigned age_motivation(unsigned age) noexcept {
    if(age<18||age>=55)return 0;
    if(age<=25)return 100;
    return 100u-(age-25u)*80u/30u;
}
inline Assessment assess(Context c) noexcept {
    if(!c.evidence_complete||c.health>100||c.hunger>100||c.thirst>100||
       c.fatigue>100||c.food_security>100||c.water_security>100||
       c.safety>100||c.care_pressure>100)return {};
    for(auto trait:c.personality)if(trait>100)return {};
    // Fictional behavioral calibration: social/care affinity may influence
    // family attention, without implying that any personality must reproduce.
    const unsigned affinity=(unsigned(c.personality[2])+c.personality[4])/2;
    const unsigned personality_percent=60u+40u*affinity/100u;
    const auto pressure=std::max({c.hunger,c.thirst,c.fatigue,100u-c.health,
        100u-c.food_security,100u-c.water_security,100u-c.safety});
    const auto opportunity=100u-pressure;
    const auto age=c.adult?age_motivation(c.age_years):0u;
    // Existing unmet needs are high-is-bad; security is high-is-good.
    // Strongest survival constraint dominates instead of averaging away
    // critical thirst or danger behind abundant food.
    const auto target=(c.immediate_danger||!c.health)?0u:
        age*opportunity*(100u-c.care_pressure/2)*personality_percent/1000000u;
    return {true,pressure,opportunity,age,personality_percent,target};
}
inline unsigned next_drive(unsigned previous,Assessment a) noexcept {
    // Missing evidence cannot be treated as safety or as a penalty.
    if(previous>100||!a.valid||a.target>100)return previous;
    if(previous<a.target)return std::min(a.target,previous+rise_per_pulse);
    return previous-std::min(previous-a.target,fall_per_pulse);
}
// Separate experimental calibration curve. Eligibility, gestation,
// biological age fertility and the existing annual roll remain external.
inline constexpr unsigned candidate_faces(unsigned a,unsigned b) noexcept {
    if(a>100||b>100)return 0;
    return minimum_faces+(maximum_faces-minimum_faces)*std::min(a,b)/100u;
}
}
