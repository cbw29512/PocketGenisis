#pragma once
#include "../core/admission_headroom.hpp"

namespace genesis::lab::full_engine {
// Retire at the completed tick boundary, before the next tick can need
// twenty additional identities after extinction. Existing live/gestation
// reservations already cover their eventual deaths/deliveries. This is a
// storage scheduling decision, never a fertility or mortality modifier.
inline bool needs_genesis_archive_boundary(const World& w,
                                          const AdmissionHeadroom& room) noexcept {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    return room.valid&&w.archive_count&&room.history_remaining<genesis_cohort_size;
#else
    (void)w;(void)room;return false;
#endif
}
}
