#pragma once
#include "event_magnitude.hpp"

namespace genesis::disease_magnitude {
// One episode-local D10. The original infection and immunity streams
// never consume this draw. Identity is stable across checkpoint resumes.
inline constexpr std::uint64_t domain=UINT64_C(0x4449534d41473131);
inline constexpr unsigned interval=60;
inline unsigned severity(std::uint64_t seed,std::uint64_t actor,
                         unsigned strain,std::uint64_t onset) noexcept {
    Rng root{seed^domain};Rng person{root.next()^actor};
    Rng kind{person.next()^strain};Rng rng{kind.next()^onset};
    return event_magnitude::roll(rng,true);
}
// At a damage pulse, remaining still includes the current pulse. The
// fixed duration and countdown are authoritative; no extra saved field.
inline bool onset_at(std::uint64_t tick,unsigned duration,unsigned remaining,
                     std::uint64_t& onset) noexcept {
    if(!remaining||remaining>duration||tick%interval)return false;
    const auto elapsed=std::uint64_t(duration-remaining+1)*interval;
    if(elapsed>tick)return false;
    onset=tick-elapsed;return true;
}
// Fictional relative magnitude curve centered on the existing pulse
// damage: 10%,30%,...,190%, rounded to nearest whole HP. Existing
// base damages 8 and 12 retain their exact mean across the ten faces.
// No changes to infection, contact, immunity or illness duration.
constexpr unsigned pulse_damage(unsigned base,unsigned level) noexcept {
    if(!base||base>100||!event_magnitude::valid(level,true))return 0;
    const auto damage=(base*(2*level-1)+5)/10;
    return damage?damage:1;
}
}
