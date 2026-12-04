#pragma once
#include "annual_world_event.hpp"
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
#include "world_event_spectrum_cache.hpp"
#endif

namespace genesis::annual_policy {
// Explicit host-only candidate. All consumers share this single policy
// selection; never mix legacy weather with spectrum recruitment.
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
using Cache=event_spectrum::RateCache;
inline constexpr bool legacy_meteor_enabled=false;
inline constexpr unsigned version=event_spectrum::rules_version;
#else
using Cache=annual_world::RateCache;
inline constexpr bool legacy_meteor_enabled=true;
inline constexpr unsigned version=0;
#endif
inline annual_world::Rates rates_at(std::uint64_t seed,std::uint64_t tick) noexcept {
    Cache cache{};return cache.at(seed,tick);
}
}
