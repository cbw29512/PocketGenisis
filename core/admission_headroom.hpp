#pragma once
#include "world.hpp"
#include <algorithm>
namespace genesis {
// Derived from the current lifecycle admission limits; read-only diagnostics.
// Physical resource limits are NOT a biological carrying-capacity estimate.
struct AdmissionHeadroom {
    std::size_t active_remaining{},history_remaining{},gestation_remaining{};
    bool valid{},blocked{};
};
inline AdmissionHeadroom admission_headroom(const World& w) noexcept {
    AdmissionHeadroom out{};
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
       w.pregnancy_count>pregnancy_capacity||
       w.pregnancy_count>descendant_capacity-w.descendant_count||
       w.descendant_count>history_capacity-w.archive_count||
       w.pregnancy_count>history_capacity-w.archive_count-w.descendant_count)return out;
    out.valid=true;
    out.active_remaining=descendant_capacity-w.descendant_count-w.pregnancy_count;
    out.history_remaining=history_capacity-w.archive_count-w.descendant_count-w.pregnancy_count;
    out.gestation_remaining=pregnancy_capacity-w.pregnancy_count;
    out.blocked=!out.active_remaining||!out.history_remaining||!out.gestation_remaining||
        w.next_citizen_id<3||w.pregnancy_count>=std::numeric_limits<std::uint64_t>::max()-w.next_citizen_id||
        w.tick>std::numeric_limits<std::uint64_t>::max()-gestation_ticks;
    return out;
}
}
