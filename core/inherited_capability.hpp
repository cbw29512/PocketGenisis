#pragma once
#include "rng.hpp"
#include <algorithm>

namespace genesis::capability {
// Separate seed domain: no change to existing terrain or birth RNG.
inline Rng individual(std::uint64_t seed,std::uint64_t id) noexcept {
    Rng domain{seed^UINT64_C(0x454e445552414e43)};
    return Rng{domain.next()^id};
}
inline std::uint8_t founding_endurance(std::uint64_t seed,std::uint64_t id) noexcept {
    auto rng=individual(seed,id);
    unsigned sum=0;
    for(unsigned i=0;i<3;++i){std::uint32_t roll{};rng.bounded(101,roll);sum+=roll;}
    return static_cast<std::uint8_t>(sum/3);
}
inline std::uint8_t inherited_endurance(std::uint64_t seed,std::uint64_t id,
                                         unsigned a,unsigned b) noexcept {
    auto rng=individual(seed,id);
    std::uint32_t roll{};rng.bounded(21,roll);
    return static_cast<std::uint8_t>(std::clamp(int((a+b)/2)+int(roll)-10,0,100));
}
// Preserve exact neutral schedule including its identity-based phase.
// 1600 ticks x 1/8 = 200 increments; 150..250 at the two extremes.
inline bool fatigue_increment(unsigned score,std::uint64_t tick,std::uint64_t id) noexcept {
    constexpr std::uint64_t period=1600;
    const auto phase=(tick%period+id%period+period-1)%period;
    const auto rate=250u-std::min(score,100u);
    return (phase+1)*rate/period!=phase*rate/period;
}
}
