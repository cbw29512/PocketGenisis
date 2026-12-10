#pragma once
#include "local_conflict_consequence.hpp"

namespace genesis::local_conflict {
// All immutable assessment fields are part of the audited decision receipt.
// Comparing only the selected action lets a forged eligible choice weight,
// risk input, or participant snapshot survive if its outcome happens to match.
inline bool same_assessment(const Assessment& a,const Assessment& b) noexcept {
    return a.admitted==b.admitted&&a.tick==b.tick&&
           a.actor==b.actor&&a.other==b.other&&
           a.x==b.x&&a.y==b.y&&a.stock==b.stock&&
           a.actor_need==b.actor_need&&a.other_need==b.other_need&&
           a.resource==b.resource&&a.personality==b.personality&&
           a.inputs.baseline==b.inputs.baseline&&
           a.inputs.factor==b.inputs.factor&&
           a.inputs.eligible==b.inputs.eligible&&
           a.distribution.valid==b.distribution.valid&&
           a.distribution.count==b.distribution.count;
}
} // namespace genesis::local_conflict
