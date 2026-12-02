#pragma once
#include "probability.hpp"
#include <limits>

namespace genesis::annual_research {
// One record per technology and cooperating community. The authoritative
// scheduler must supply paid work and retained prerequisite knowledge.
struct AnnualState {
    std::uint64_t last_year{};
    std::uint64_t attempts{}, failures{}, advances{};
    std::uint8_t level{}, historical_max{};
    bool checked{};
};
// Provisional calibration: each AI level removes one percentage point
// from the unmodified annual advancement chance. Level 100 is complete.
constexpr probability::BasisPoints ai_base_chance(unsigned level) noexcept {
    return level<100 ? static_cast<probability::BasisPoints>((100-level)*100) : 0;
}
enum class Outcome { invalid, ineligible, already_checked, complete, failed, advanced };
struct AnnualResult {
    Outcome outcome{};
    std::uint32_t winning_faces{};
};
inline AnnualResult resolve(AnnualState& state, std::uint64_t year,
    unsigned maximum, probability::ResearchInput input,
    std::uint32_t roll) noexcept {
    if ((maximum!=5 && maximum!=100) || state.level>maximum ||
        state.historical_max>maximum || state.level>state.historical_max ||
        state.failures>state.attempts ||
        state.advances!=state.attempts-state.failures ||
        (!state.checked && (state.attempts!=0 || state.last_year!=0)) ||
        (state.checked && state.attempts==0) ||
        roll>=probability::faces ||
        (state.checked && year<state.last_year)) return {Outcome::invalid,0};
    if (state.checked && year==state.last_year) return {Outcome::already_checked,0};
    if (state.level==maximum) return {Outcome::complete,0};
    if (!input.prerequisites_met || !input.work_paid ||
        !input.equivalent_contributors) return {Outcome::ineligible,0};
    if (state.attempts==std::numeric_limits<std::uint64_t>::max())
        return {Outcome::invalid,0};
    if (maximum==100) input.base_chance=ai_base_chance(state.level);
    const auto chance=probability::annual_research_threshold(input);
    state.checked=true;
    state.last_year=year;
    ++state.attempts;
    if (!probability::succeeds(roll,chance)) {
        ++state.failures;
        return {Outcome::failed,chance};
    }
    ++state.level;
    ++state.advances;
    if (state.level>state.historical_max) state.historical_max=state.level;
    return {Outcome::advanced,chance};
}
} // namespace genesis::annual_research
