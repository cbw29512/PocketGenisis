#pragma once
#include "inherited_capability.hpp"

namespace genesis::military {
// Separate fictional natal disposition; never infer aggression or consent
// from risk tolerance, compassion, strength, or any existing trait.
// These provisional draws match the current natal personality range and
// inheritance perturbation, but use a private identity-keyed RNG domain.
inline constexpr unsigned inclination_version=1;
inline constexpr std::uint64_t inclination_domain=UINT64_C(0x4D494C494E434C31);
inline std::uint8_t natal(std::uint64_t seed,std::uint64_t id) noexcept {
    auto rng=capability::individual(seed,id,inclination_domain);
    std::uint32_t roll{};rng.bounded(101,roll);
    return static_cast<std::uint8_t>(roll);
}
inline std::uint8_t inherit(std::uint64_t seed,std::uint64_t id,
                            unsigned a,unsigned b) noexcept {
    auto rng=capability::individual(seed,id,inclination_domain);
    std::uint32_t roll{};rng.bounded(21,roll);
    return static_cast<std::uint8_t>(std::clamp(int((a+b)/2)+int(roll)-10,0,100));
}
inline bool valid_inclination(std::uint64_t id,unsigned value) noexcept {
    return id>=3?value<=100:value==0;
}
}
