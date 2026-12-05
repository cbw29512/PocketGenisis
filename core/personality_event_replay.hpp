#pragma once
#include "personality_development.hpp"
#include "rng.hpp"

namespace genesis::personality_development {
// Independent event/identity domain. A repeated source yields the same
// face, not another chance. Source admission must still reject duplicates.
inline constexpr std::uint64_t experience_domain=UINT64_C(0x5045525345565431);
inline unsigned event_roll(std::uint64_t seed,std::uint64_t pixel_id,
                           std::uint64_t event_id) noexcept {
    Rng root{seed^experience_domain};
    Rng actor{root.next()^pixel_id};
    Rng event{actor.next()^event_id};
    std::uint32_t roll{};
    event.bounded(faces,roll);
    return roll;
}
inline bool same_receipt(const Receipt& a,const Receipt& b) noexcept {
    const auto& x=a.source;const auto& y=b.source;
    return a.valid&&b.valid&&x.pixel_id==y.pixel_id&&x.event_id==y.event_id&&
        x.tick==y.tick&&x.sequence==y.sequence&&x.experience==y.experience&&
        x.significance==y.significance&&x.impact==y.impact&&
        x.verified_participation&&y.verified_participation&&a.roll==b.roll&&
        a.before==b.before&&a.after==b.after&&a.trait==b.trait&&
        a.requested_delta==b.requested_delta&&a.applied_delta==b.applied_delta;
}
// Caller independently verifies actual event participation and uniqueness.
// Never advance state on a corrupt or mismatched receipt.
inline bool replay(State& state,const Receipt& record,std::uint64_t seed) noexcept {
    if(record.roll!=event_roll(seed,record.source.pixel_id,record.source.event_id))return false;
    const auto expected=resolve(state,record.source,record.roll);
    if(!same_receipt(expected,record))return false;
    state.developed=expected.after;state.last_sequence=record.source.sequence;
    state.last_tick=record.source.tick;return true;
}
}
