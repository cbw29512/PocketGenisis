#pragma once
#include "world_event_spectrum.hpp"

namespace genesis::annual_disease {
// Fictional annual introductions use the two existing strain owners.
// Activation and the actual severity roll are authoritative, not titles.
inline constexpr unsigned version=1;
inline constexpr unsigned interval=60;
constexpr bool admitted(const event_spectrum::Proposal& p) noexcept {
    return p.band==event_spectrum::Band::catastrophic&&p.conditional_face==10&&
        unsigned(p.severity)>=1&&unsigned(p.severity)<=10&&
        (p.family==event_spectrum::Family::black_death||
         p.family==event_spectrum::Family::influenza);
}
constexpr unsigned strain(const event_spectrum::Proposal& p) noexcept {
    return p.family==event_spectrum::Family::black_death?0u:1u;
}
inline event_spectrum::Proposal due(std::uint64_t seed,std::uint64_t tick) noexcept {
    if(!tick||tick%interval)return {};
    const auto p=event_spectrum::schedule(seed,annual_world::year_at(tick));
    // The annual date can fall between health pulses. Apply once at the
    // first pulse on or after it, including the final pulse of the year.
    return admitted(p)&&p.tick<=tick&&tick-p.tick<interval?p:event_spectrum::Proposal{};
}
constexpr unsigned modifier(const event_spectrum::Proposal& p) noexcept {
    return admitted(p)?10*unsigned(p.severity):0;
}
inline constexpr std::uint64_t selection_domain=UINT64_C(0x444953414e4e5531);
inline std::uint64_t rank(std::uint64_t seed,std::uint64_t year,std::uint64_t id) noexcept {
    Rng root{seed^selection_domain};Rng event{root.next()^year};
    Rng actor{event.next()^id};return actor.next();
}
}
