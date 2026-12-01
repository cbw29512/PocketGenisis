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
} // namespace genesis::probability
