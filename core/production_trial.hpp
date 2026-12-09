#pragma once
#include "rng.hpp"
#include "probability.hpp"

namespace genesis::production_trial {
// Shared deterministic manufacturing trial. The owner supplies the
// eligible noncertain threshold, not a recipe or a default success rate.
inline constexpr unsigned version=1;
inline constexpr std::uint64_t domain=UINT64_C(0x50524f4454524931);
struct Record {
    std::uint64_t tick{},actor{},organization{};
    std::uint16_t winning_faces{},roll{};
};
inline bool valid(const Record& r,std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(!r.tick)return !r.actor&&!r.organization&&!r.winning_faces&&!r.roll;
    return r.tick<=tick&&r.actor>=3&&r.actor<next_id&&r.organization&&
        r.organization<=r.tick&&r.winning_faces&&r.winning_faces<probability::faces&&
        r.roll<probability::faces;
}
inline unsigned draw(std::uint64_t seed,std::uint64_t tick,std::uint64_t actor,
                     std::uint64_t organization) noexcept {
    Rng root{seed^domain};Rng date{root.next()^tick};
    Rng person{date.next()^actor};Rng local{person.next()^organization};
    std::uint32_t roll{};local.bounded(probability::faces,roll);return roll;
}
inline bool replay(const Record& r,std::uint64_t seed) noexcept {
    return !r.tick||r.roll==draw(seed,r.tick,r.actor,r.organization);
}
inline bool succeeded(const Record& r) noexcept {
    return r.tick&&probability::succeeds(r.roll,r.winning_faces);
}
}
