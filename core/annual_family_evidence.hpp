#pragma once
#include <cstdint>
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "family_eligibility.hpp"
#endif
namespace genesis::annual_family {
// Transient host-only observation of an actual decision. Never a saved
// timer, a duplicate draw, or a new source of authoritative state.
struct RollEvidence {
    std::uint64_t tick{},year{},initiator{},partner{};
    unsigned base_faces{},fertility_bps{},winning_faces{},roll{},total_faces{};
    bool success{},founder_bridge{};
    unsigned health_bps{10000},nutrition_odds_bps{10000},motivation_bps{10000};
};
using RollSink=void(*)(void*,const RollEvidence&) noexcept;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
struct RejectionEvidence {
    std::uint64_t tick{},year{},initiator{};
    family_rules::Rejection reason{};
};
using RejectionSink=void(*)(void*,const RejectionEvidence&) noexcept;
inline RejectionSink rejection_sink=nullptr;
inline void* rejection_context=nullptr;
inline void observe_rejection(const RejectionEvidence& e) noexcept {
    if(rejection_sink)rejection_sink(rejection_context,e);
}
#endif
inline RollSink roll_sink=nullptr;
inline void* roll_context=nullptr;
inline void observe_roll(const RollEvidence& e) noexcept {
    if(roll_sink)roll_sink(roll_context,e);
}
}
