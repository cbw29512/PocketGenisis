#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace genesis::probability {
// Basis points preserve half a d1000 point until final resolution.
using BasisPoints = std::int32_t;
inline constexpr BasisPoints full = 10000;
inline constexpr std::uint32_t faces = 1000;
struct TechnologyModifier {
    BasisPoints benefit{};
    BasisPoints counterweight{};
};
constexpr TechnologyModifier ordinary_level(unsigned level) noexcept {
    // Invalid levels cannot silently grant additional benefits.
    return level <= 5 ? TechnologyModifier{BasisPoints(level*10), BasisPoints(level*5)}
                      : TechnologyModifier{};
}
// Shared signed adjustment: clamp once, preserving fractions until the die boundary.
// Inputs may be accumulated in wide arithmetic; even INT64 extrema are safe.
constexpr BasisPoints adjusted_chance(BasisPoints baseline,std::int64_t delta) noexcept {
    if(baseline<0||baseline>full)return 0;
    return delta<=-std::int64_t(baseline)?0:delta>=std::int64_t(full)-baseline?full:
        static_cast<BasisPoints>(baseline+delta);
}
constexpr std::uint32_t threshold(BasisPoints chance) noexcept {
    // Round down only at the final roll boundary.
    return chance <= 0 ? 0u : chance >= full ? faces
         : static_cast<std::uint32_t>(chance/10);
}
constexpr std::uint32_t research_threshold(BasisPoints chance) noexcept {
    // Research never becomes certain; ineligible work remains impossible.
    const auto value = threshold(chance);
    return value >= faces ? faces-1 : value;
}
constexpr bool succeeds(std::uint32_t zero_based_roll,
                        std::uint32_t winning_faces) noexcept {
    return zero_based_roll < faces && winning_faces <= faces
        && zero_based_roll < winning_faces;
}
// Shared pure table lookup for D10, D100, D1000 and explicitly
// versioned precision exceptions. Counts are exact, conditional face
// allocations, not independent event probabilities. No RNG or side effects.
template<unsigned Faces,std::size_t N>
constexpr bool select_face(const std::array<unsigned,N>& counts,unsigned roll,
                           std::size_t& selected) noexcept {
    static_assert(Faces>0&&N>0,"nonempty dice table required");
    selected=N;
    if(roll>=Faces)return false;
    unsigned total=0;
    for(auto n:counts){
        if(n>Faces-total)return false;
        total+=n;
    }
    // Validate the entire row before returning any result.
    if(total!=Faces)return false;
    for(std::size_t i=0;i<N;++i){
        if(roll<counts[i]){selected=i;return true;}
        roll-=counts[i];
    }
    return false;
}
// Provisional conservative workforce curve: each doubling adds one
// percent relative to the existing chance, not one percentage point.
// Input is actual equivalent annual contributors, not population.
constexpr unsigned workforce_bonus_percent(std::uint32_t contributors) noexcept {
    std::uint64_t n = std::uint64_t(contributors) + 1;
    unsigned bonus = 0;
    while (n > 1) { n >>= 1; ++bonus; }
    return bonus;
}
// Population is a pool of potential contributors, not additional paid labor.
// Reuse the larger of the two logarithmic bonuses to avoid counting a paid
// researcher twice. A zero population input preserves the legacy rule.
inline constexpr unsigned population_policy_version=1;
constexpr unsigned research_scale_bonus(std::uint32_t workers,std::uint32_t population) noexcept {
    return workforce_bonus_percent(workers>population?workers:population);
}
struct ResearchInput {
    BasisPoints base_chance{};
    BasisPoints relevant_modifier{};
    std::uint32_t equivalent_contributors{};
    bool prerequisites_met{};
    bool work_paid{};
    std::uint32_t eligible_population{};
};
constexpr std::uint32_t annual_research_threshold(ResearchInput input) noexcept {
    if (!input.prerequisites_met || !input.work_paid ||
        !input.equivalent_contributors || input.base_chance <= 0) return 0;
    // Wide arithmetic prevents overflow from accumulated modifiers.
    const auto adjusted = std::int64_t(input.base_chance) + input.relevant_modifier;
    if (adjusted <= 0) return 0;
    const auto weighted = adjusted *
        (100 + research_scale_bonus(input.equivalent_contributors,input.eligible_population)) / 100;
    return research_threshold(weighted >= full ? full : BasisPoints(weighted));
}
} // namespace genesis::probability
