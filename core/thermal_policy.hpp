#pragma once
#include <cstdint>

namespace genesis::thermal {
// Dimensionless candidate stress, not a medical heat index or wind chill.
// All values are explicit experiment parameters; no hidden RNG or timers.
inline constexpr unsigned rules_version=2;
// Provisional attenuation at full structure condition, not a technology-level modifier.
inline constexpr unsigned shelter_cold_relief=60,shelter_heat_relief=35;
inline constexpr int cold_start=100,cold_full=-200,heat_start=240,heat_full=340;
inline constexpr unsigned max_extra_food_percent=25,max_extra_water_percent=50;
inline constexpr unsigned fatigue_period=3200;
struct Exposure {
    int temperature{}; // tenths of Celsius
    bool rain{};        // regional precipitation, not measured body wetness
    bool sanctuary{};
};
struct Stress {unsigned cold{},heat{};};
constexpr unsigned scaled(int value,int low,int high) noexcept {
    return value<=low?0u:value>=high?100u:
        static_cast<unsigned>((value-low)*100/(high-low));
}
constexpr Stress evaluate(Exposure e) noexcept {
    if(e.sanctuary)return {};
    // Branch before subtraction to avoid overflow on malformed input.
    auto cold=e.temperature<=cold_full?100u:e.temperature>=cold_start?0u:
        scaled(cold_start-e.temperature,0,cold_start-cold_full);
    const auto heat=scaled(e.temperature,heat_start,heat_full);
    if(e.rain) cold=cold+cold/5>100?100:cold+cold/5;
    return {cold,heat};
}
constexpr Stress sheltered(Stress stress,unsigned condition) noexcept {
    const auto bounded=condition>100?100:condition;
    const auto cold=stress.cold>100?100:stress.cold;
    const auto heat=stress.heat>100?100:stress.heat;
    return {cold*(10000-bounded*shelter_cold_relief)/10000,
            heat*(10000-bounded*shelter_heat_relief)/10000};
}
constexpr unsigned extra_annual(unsigned baseline,unsigned stress,unsigned maximum) noexcept {
    const auto bounded=stress>100?100:stress;
    const auto cap=maximum>100?100:maximum;
    return static_cast<unsigned>(std::uint64_t(baseline)*bounded*cap/10000);
}
// Exact fractional pulse over a fixed period for a constant exposure.
// The phase is derived from the tick and ID, not stored in the Citizen.
constexpr unsigned pulse(unsigned rate,unsigned period,std::uint64_t tick,
                         std::uint64_t id) noexcept {
    if(!period)return 0;
    const auto phase=(tick%period+id%period)%period;
    return static_cast<unsigned>((phase+1)*rate/period-phase*rate/period);
}
constexpr unsigned fatigue_pulse(Stress s,std::uint64_t tick,std::uint64_t id) noexcept {
    const auto worst=s.cold>s.heat?s.cold:s.heat;
    return pulse(worst>100?100:worst,fatigue_period,tick,id);
}
}
