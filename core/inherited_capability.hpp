#pragma once
#include "rng.hpp"
#include <algorithm>

namespace genesis::capability {
// Separate seed domain: no change to existing terrain or birth RNG.
inline constexpr std::uint64_t endurance_domain=UINT64_C(0x454e445552414e43),perception_domain=UINT64_C(0x504552434550544e),constitution_domain=UINT64_C(0x434f4e5354495431),strength_domain=UINT64_C(0x535452454e475448),intelligence_domain=UINT64_C(0x494e54454c4c4947);
inline Rng individual(std::uint64_t seed,std::uint64_t id,std::uint64_t key=endurance_domain) noexcept {
    Rng domain{seed^key};
    return Rng{domain.next()^id};
}
inline std::uint8_t founding_score(std::uint64_t seed,std::uint64_t id,std::uint64_t key) noexcept {
    auto rng=individual(seed,id,key);
    unsigned sum=0;
#ifdef PG_RPG_BIRTH_ROLL_PROBE
    // Three d6, linearly mapped from 3..18 into the existing 0..100 scale.
    for(unsigned i=0;i<3;++i){std::uint32_t roll{};rng.bounded(6,roll);sum+=roll;}
    return static_cast<std::uint8_t>((sum*100+7)/15);
#else
    for(unsigned i=0;i<3;++i){std::uint32_t roll{};rng.bounded(101,roll);sum+=roll;}
    return static_cast<std::uint8_t>(sum/3);
#endif
}
inline std::uint8_t inherited_score(std::uint64_t seed,std::uint64_t id,
                                    unsigned a,unsigned b,std::uint64_t key) noexcept {
#ifdef PG_RPG_BIRTH_ROLL_PROBE
    // Independent birth roll: no parental bias in this alternative model.
    (void)a;(void)b;
    return founding_score(seed,id,key);
#else
    auto rng=individual(seed,id,key);
    std::uint32_t roll{};rng.bounded(21,roll);
    return static_cast<std::uint8_t>(std::clamp(int((a+b)/2)+int(roll)-10,0,100));
#endif
}
inline std::uint8_t founding_endurance(std::uint64_t seed,std::uint64_t id) noexcept {
    return founding_score(seed,id,endurance_domain);
}
inline std::uint8_t inherited_endurance(std::uint64_t seed,std::uint64_t id,unsigned a,unsigned b) noexcept {
    return inherited_score(seed,id,a,b,endurance_domain);
}
// Natural family influence is deliberately small and does not compound.
inline constexpr std::int8_t parental_aptitude(unsigned a,unsigned b) noexcept {
    return static_cast<std::int8_t>((int((a+b)/2)-50)/10);
}
inline constexpr int perception_radius(unsigned score) noexcept {
    return 6+int((std::min(score,100u)*4+50)/100);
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
