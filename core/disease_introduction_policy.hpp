#pragma once
#include <cstdint>

namespace genesis::disease_introduction {
// One environmental opportunity per existing strain every 3600 ticks.
// These are fictional calibration parameters, not real disease estimates.
// Preserve the qualified control and native 10,000-face precision.
inline constexpr std::uint32_t faces=10000,interval=3600;
inline constexpr unsigned control_winning_faces=5;
#ifdef PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT
#if !defined(PG_DISPOSABLE_4096_PROBE) || !defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Disease introduction calibration is restricted to the disposable Genesis host"
#endif
inline constexpr unsigned version=1,winning_faces=500;
#else
inline constexpr unsigned version=0,winning_faces=control_winning_faces;
#endif
static_assert(winning_faces<=faces);
constexpr bool opportunity(std::uint64_t tick) noexcept {
    // Preserve the control's original modulo behavior, including tick zero.
    return tick%interval==0;
}
}
