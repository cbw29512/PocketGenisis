#pragma once
#include "../core/admission_headroom.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../storage/lab_full_history_segment.hpp"
#endif

namespace genesis::lab::full_engine {
// Retire at the completed tick boundary, before the next tick can need
// twenty additional identities after extinction. Existing live/gestation
// reservations already cover their eventual deaths/deliveries. This is a
// storage scheduling decision, never a fertility or mortality modifier.
inline bool needs_genesis_archive_boundary(const World& w,
                                          const AdmissionHeadroom& room) noexcept {
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    // Close a durable segment when a death batch is ready, even when
    // population headroom is plentiful. Never retain lifetime dead state.
    return room.valid&&w.archive_count&&
        (w.archive_count>=storage::lab_full_history::segment_capacity||
         room.history_remaining<genesis_cohort_size);
#elif defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT)
    return room.valid&&w.archive_count&&room.history_remaining<genesis_cohort_size;
#else
    (void)w;(void)room;return false;
#endif
}
}
