#pragma once
#include <cstdint>
namespace genesis::annual_family {
// Transient host-only observation of an actual decision. Never a saved
// timer, a duplicate draw, or a new source of authoritative state.
struct RollEvidence {
    std::uint64_t tick{},year{},initiator{},partner{};
    unsigned base_faces{},fertility_bps{},winning_faces{},roll{},total_faces{};
    bool success{},founder_bridge{};
};
using RollSink=void(*)(void*,const RollEvidence&) noexcept;
inline RollSink roll_sink=nullptr;
inline void* roll_context=nullptr;
inline void observe_roll(const RollEvidence& e) noexcept {
    if(roll_sink)roll_sink(roll_context,e);
}
}
