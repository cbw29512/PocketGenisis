#pragma once
#include "inherited_capability.hpp"

namespace genesis::garden {
// Independent identity-keyed streams: no Watcher attributes or shared
// survival/reproduction RNG consumption. Raw 3d6 times five: 15..90.
inline std::uint8_t birth_attribute(std::uint64_t seed,std::uint64_t id,
                                    std::uint64_t domain) noexcept {
    auto rng=capability::individual(seed,id,domain);
    unsigned sum=0;
    for(unsigned i=0;i<3;++i) {
        std::uint32_t roll{};
        rng.bounded(6,roll);
        sum+=roll+1;
    }
    return static_cast<std::uint8_t>(sum*5);
}
inline std::uint8_t birth_personality(std::uint64_t seed,std::uint64_t id,
                                      unsigned trait) noexcept {
    auto rng=capability::individual(seed,id,UINT64_C(0x4741524454524149)^trait);
    std::uint32_t roll{};
    rng.bounded(101,roll);
    return static_cast<std::uint8_t>(roll);
}
}
