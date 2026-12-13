#pragma once
#include "discovery.hpp"
#include <cstdint>
namespace genesis::technology_effects {
// Existing research state owns retained levels. Historical maxima, founder
// masks, and knowledge in unrelated communities are not operating levels.
// This lookup uses the current membership model; geographic reconciliation
// remains required before asserting that membership represents locality.
#ifdef PG_D1000_RESEARCH_PROBE
struct Retained {
    std::uint64_t community{};
    unsigned level{};
};
inline Retained retained(const discovery::State& state,const Citizen& actor,
                         discovery::Tech tech) noexcept {
    if(!founder_policy::is_mortal(actor.id)||!actor.health||
       tech>=discovery::tech_count||state.holder_count>state.holders.size()||
       state.community_count>state.communities.size())return {};
    const auto* holder=discovery::holder_at(state,actor.id);
    if(!holder||holder->community>=state.community_count)return {};
    const auto& community=state.communities[holder->community];
    const auto level=community.annual[tech].level;
    if(!community.id||level>5)return {};
    return {community.id,level};
}
#endif
// Shared relative D100 labor weight: scale the existing personality
// factor, never create eligibility or remove other positive candidates.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned local_work_factor(unsigned base,unsigned level) noexcept {
    return std::min<unsigned>(decision_probability::maximum_factor,
        base*(probability::full+probability::operating_level(level).benefit)/probability::full);
}
#endif
enum class Die : unsigned { d100=100,d1000=1000 };
// Pure calculation for a future, already-eligible success check. It never
// selects a mechanic, draws RNG or assumes that a deterministic action rolls.
// Caller sums relevant eligible modifiers in basis points before calling.
struct Exposure {
    bool eligible{};
    std::uint32_t faces{},baseline_faces{},effective_faces{};
    probability::BasisPoints configured_bp{};
};
constexpr Exposure signed_exposure(bool eligible,Die die,
        probability::BasisPoints baseline,std::int64_t delta_bp) noexcept {
    const auto faces=static_cast<unsigned>(die);
    if(!eligible||(faces!=100&&faces!=1000)||baseline<0||
       baseline>probability::full)return {};
    const auto quantum=static_cast<probability::BasisPoints>(probability::full/faces);
    const auto baseline_faces=static_cast<std::uint32_t>(baseline/quantum);
    // Only temper an outcome that can already go either way on this die.
    // Guard after summing the stack so separate modifiers cannot erase a face.
    if(baseline_faces==0||baseline_faces==faces)
        return {true,faces,baseline_faces,baseline_faces,baseline};
    const auto adjusted=probability::adjusted_chance(baseline,delta_bp);
    const auto bounded=static_cast<probability::BasisPoints>(
        adjusted<quantum?quantum:adjusted==probability::full?probability::full-1:adjusted);
    return {true,faces,baseline_faces,static_cast<std::uint32_t>(bounded/quantum),bounded};
}
// Preserve the historical benefit-only API and its rejection of penalties.
constexpr Exposure success_exposure(bool eligible,Die die,
        probability::BasisPoints baseline,std::int64_t benefit_bp) noexcept {
    return benefit_bp<0?Exposure{}:signed_exposure(eligible,die,baseline,benefit_bp);
}
}
