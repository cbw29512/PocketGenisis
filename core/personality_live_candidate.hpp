#pragma once
#ifndef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#error "Personality state adapter requires the isolated personality host profile"
#endif
#include "population.hpp"
#include "personality_development.hpp"

namespace genesis::personality_development {
// No extra persistent copy of developed traits. The existing Citizen array
// feeds all current decision owners, including utility AI and reproduction.
inline State project(const Citizen& c) noexcept {
    return {c.id,c.birth_personality,c.personality,c.personality_sequence,c.personality_tick};
}
// Candidate adapter for a previously verified event. The caller must own
// source deduplication, sanctuary admission and the committed evidence sink.
inline Receipt propose(const World& w,const Exposure& e,unsigned roll) noexcept {
    const auto* c=live_citizen(w,e.pixel_id);
    if(!c||!c->health||e.tick!=w.tick||e.tick<c->birth_tick||!valid_agent(*c))return {};
    return resolve(project(*c),e,roll);
}
// Called only inside a future authoritative transaction. A successful
// callback here is an admission assertion, not a durable storage guarantee.
template<class Admit>
inline Receipt apply(World& w,const Exposure& e,unsigned roll,const Admit& admit) noexcept {
    const auto receipt=propose(w,e,roll);
    if(!receipt.valid||!admit(receipt))return {};
    const auto slot=live_slot(w,e.pixel_id);
    if(slot<2||slot==live_capacity)return {};
    auto& c=w.descendants[slot-2];
    c.personality=receipt.after;
    c.personality_sequence=e.sequence;c.personality_tick=e.tick;
    return receipt;
}
}
