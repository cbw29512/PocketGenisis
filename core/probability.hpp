#pragma once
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
// Provisional conservative workforce curve: each doubling adds one
// percent relative to the existing chance, not one percentage point.
// Input is actual equivalent annual contributors, not population.
constexpr unsigned workforce_bonus_percent(std::uint32_t contributors) noexcept {
    std::uint64_t n = std::uint64_t(contributors) + 1;
    unsigned bonus = 0;
    while (n > 1) { n >>= 1; ++bonus; }
    return bonus;
}
struct ResearchInput {
    BasisPoints base_chance{};
    BasisPoints relevant_modifier{};
    std::uint32_t equivalent_contributors{};
    bool prerequisites_met{};
    bool work_paid{};
};
constexpr std::uint32_t annual_research_threshold(ResearchInput input) noexcept {
    if (!input.prerequisites_met || !input.work_paid ||
        !input.equivalent_contributors || input.base_chance <= 0) return 0;
    // Wide arithmetic prevents overflow from accumulated modifiers.
    const auto adjusted = std::int64_t(input.base_chance) + input.relevant_modifier;
    if (adjusted <= 0) return 0;
    const auto weighted = adjusted *
        (100 + workforce_bonus_percent(input.equivalent_contributors)) / 100;
    return research_threshold(weighted >= full ? full : BasisPoints(weighted));
}
} // namespace genesis::probability
