#pragma once
#include <cstdint>

namespace genesis::world_policy {
// Version 1 experimental policy. 10001 is an explicit native-rule sentinel,
// not a percentage. Every other value is a probability in basis points.
inline constexpr std::uint16_t native=10001, certainty=10000;
struct Disease {
    std::uint16_t introduction{native}, transmission{native};
    constexpr bool valid() const noexcept {
        return introduction<=native&&transmission<=native;
    }
    constexpr unsigned introduction_chance() const noexcept {
        return introduction==native?5u:introduction;
    }
    constexpr unsigned contact_chance(unsigned baseline) const noexcept {
        return transmission==native?baseline:transmission;
    }
};
static_assert(sizeof(Disease)==4,"No per-citizen rules allocation");
}
