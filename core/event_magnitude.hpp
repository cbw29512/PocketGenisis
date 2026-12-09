#pragma once
#include "rng.hpp"

namespace genesis::event_magnitude {
// The occurrence owner supplies the eligibility decision. A failed gate
// consumes no magnitude draw. Zero is a sentinel, never a D10 result.
inline constexpr unsigned faces=10;
inline unsigned roll(Rng& rng,bool eligible) noexcept {
    if(!eligible)return 0;
    std::uint32_t raw{};
    return rng.bounded(faces,raw)?raw+1:0;
}
constexpr bool valid(unsigned face,bool eligible) noexcept {
    return eligible?(face>=1&&face<=faces):face==0;
}
// Preserve the existing 1,000-coordinate damage distribution and wound
// interface. The D10 chooses a tier; an independent D100 resolves detail
// inside that tier. Neither roll grants additional damage or occurrence.
struct Damage {
    unsigned severity{},detail{};
    constexpr bool valid() const noexcept {
        return severity>=1&&severity<=10&&detail>=1&&detail<=100;
    }
    constexpr unsigned coordinate() const noexcept {
        return valid()?(severity-1)*100+(detail-1):1000;
    }
};
inline Damage damage(Rng& rng,bool eligible) noexcept {
    const auto severity=roll(rng,eligible);
    if(!severity)return {};
    std::uint32_t raw{};
    if(!rng.bounded(100,raw))return {};
    return {severity,raw+1};
}
}
