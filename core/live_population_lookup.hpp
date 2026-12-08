#pragma once
#include "world.hpp"

namespace genesis {
inline constexpr std::size_t live_capacity=descendant_capacity+2;
// Slots are transient: valid only while the active array is not compacted.
inline std::size_t live_slot(const World& w,std::uint64_t id) noexcept {
    if(id==1||id==2) return static_cast<std::size_t>(id-1);
    // Active array is ID sorted; binary lookup avoids scanning every agent.
    std::size_t lo=0,hi=w.descendant_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(w.descendants[mid].id<id) lo=mid+1;
        else hi=mid;
    }
    return lo<w.descendant_count&&w.descendants[lo].id==id?lo+2:live_capacity;
}
inline const Citizen* live_citizen(const World& w,std::uint64_t id) noexcept {
    const auto slot=live_slot(w,id);
    if(slot==live_capacity) return nullptr;
    return slot<2?&w.founders[slot]:&w.descendants[slot-2];
}
}
