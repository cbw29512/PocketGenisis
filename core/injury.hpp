#pragma once
#include <cstdint>

namespace genesis::injury {
// Common deterministic damage arithmetic. The source is a candidate
// attribution, not a persisted DeathCause. A caller must still qualify
// the real exposure and route lethal outcomes through the archive owner.
enum class Source : std::uint8_t {
    deprivation, disease, wildlife, accident, violence, warfare, disaster
};
struct Exposure {
    Source source{};
    unsigned health{};
    unsigned requested_damage{};
    bool immortal{},protected_from_hazard{};
};
enum class Outcome : std::uint8_t { invalid, already_dead, protected_target, unchanged, injured, fatal };
struct Receipt {
    Outcome outcome{Outcome::invalid};
    Source source{};
    unsigned health_before{},health_after{},damage{};
};
inline constexpr Receipt resolve(Exposure e) noexcept {
    if(unsigned(e.source)>unsigned(Source::disaster)||e.health>100)return {};
    if(!e.health)return {Outcome::already_dead,e.source,0,0,0};
    if(e.protected_from_hazard)
        return {Outcome::protected_target,e.source,e.health,e.health,0};
    const unsigned floor=e.immortal?1u:0u;
    const unsigned available=e.health-floor;
    const unsigned actual=e.requested_damage<available?e.requested_damage:available;
    const unsigned remaining=e.health-actual;
    return {actual?(remaining?Outcome::injured:Outcome::fatal):Outcome::unchanged,
            e.source,e.health,remaining,actual};
}
}
