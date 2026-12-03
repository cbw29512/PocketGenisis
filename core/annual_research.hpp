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
    // Cumulative exposure, not a floating-point estimate. One success in
    // expectation is 1,000,000 units. These fields require explicit codec
    // admission before the research probe may enter persistent worlds.
    std::uint64_t configured_ppm{}, effective_ppm{};
};
inline constexpr std::uint64_t ppm_per_success=1000000;
constexpr std::uint64_t configured_probability_ppm(probability::BasisPoints chance) noexcept {
    return chance<=0 ? 0u : chance>=probability::full ? ppm_per_success
         : static_cast<std::uint64_t>(chance)*100u;
}
constexpr std::uint64_t effective_probability_ppm(std::uint32_t winning_faces) noexcept {
    // The native d1000 threshold is exact at this scale.
    return static_cast<std::uint64_t>(winning_faces)*1000u;
}
constexpr bool exposure_valid(std::uint64_t exposure,std::uint64_t attempts) noexcept {
    // Compare without overflowing attempts * ppm_per_success.
    return exposure/ppm_per_success<attempts ||
           (exposure/ppm_per_success==attempts && exposure%ppm_per_success==0);
}
// Provisional calibration: each AI level removes one percentage point
// from the unmodified annual advancement chance. Level 100 is complete.
constexpr probability::BasisPoints ai_base_chance(unsigned level) noexcept {
    return level<100 ? static_cast<probability::BasisPoints>((100-level)*100) : 0;
}
// Research complexity for one ordinary technology. The approved counterweight
// is 5 basis points per retained level (500 PPM). The matching benefit stays
// off this threshold: the ten approved targets are deterministic transactions
// or absent, and adding the benefit here would make the next level easier.
// AI keeps ai_base_chance and does not take this term. ordinary_level above
// 5 is already zero.
constexpr probability::BasisPoints research_complexity_modifier(unsigned level,
                                                               unsigned maximum) noexcept {
    if(maximum!=5) return 0;
    return static_cast<probability::BasisPoints>(-probability::ordinary_level(level).counterweight);
}
// Shared state admission for resolution and the component codec.
// Teaching may grant retained knowledge without a research attempt; do
// not infer advances from level or historical maximum.
constexpr bool valid(const AnnualState& s,unsigned maximum,std::uint64_t year) noexcept {
    if((maximum!=5&&maximum!=100)||s.level>maximum||
       s.historical_max>maximum||s.level>s.historical_max||
       s.failures>s.attempts||s.advances!=s.attempts-s.failures||
       (!s.checked&&(s.attempts||s.last_year))||
       (s.checked&&(!s.attempts||s.last_year>year))||
       !exposure_valid(s.configured_ppm,s.attempts)||
       s.configured_ppm%100||s.effective_ppm%1000)return false;
    // Each eligible native d1000 research roll has at most 999 winning
    // faces. Use division rather than a potentially overflowing product.
    constexpr std::uint64_t cap=999000;
    if(s.effective_ppm/cap>s.attempts||
       (s.effective_ppm/cap==s.attempts&&s.effective_ppm%cap))return false;
    // Each recorded advance required at least one winning face.
    return s.advances<=s.effective_ppm/1000;
}
enum class Outcome { invalid, ineligible, already_checked, complete, failed, advanced };
struct AnnualResult {
    Outcome outcome{};
    std::uint32_t winning_faces{};
};
inline AnnualResult resolve(AnnualState& state, std::uint64_t year,
    unsigned maximum, probability::ResearchInput input,
    std::uint32_t roll) noexcept {
    if (!valid(state,maximum,year)||roll>=probability::faces)
        return {Outcome::invalid,0};
    if (state.checked && year==state.last_year) return {Outcome::already_checked,0};
    if (state.level==maximum) return {Outcome::complete,0};
    if (!input.prerequisites_met || !input.work_paid ||
        !input.equivalent_contributors) return {Outcome::ineligible,0};
    if (state.attempts==std::numeric_limits<std::uint64_t>::max())
        return {Outcome::invalid,0};
    if (maximum==100) input.base_chance=ai_base_chance(state.level);
    const auto chance=probability::annual_research_threshold(input);
    const auto configured=configured_probability_ppm(input.base_chance);
    const auto effective=effective_probability_ppm(chance);
    const auto limit=std::numeric_limits<std::uint64_t>::max();
    // Reject before altering the annual record, even at integer boundaries.
    if (configured>limit-state.configured_ppm || effective>limit-state.effective_ppm)
        return {Outcome::invalid,0};
    state.configured_ppm+=configured;
    state.effective_ppm+=effective;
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
