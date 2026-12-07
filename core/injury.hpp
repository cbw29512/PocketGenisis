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

// Shared treatment proposal, not a medical service or a second health pool.
// The caller owns actual wound provenance, access, costs and persisted cadence.
// It must reserve the opportunity before drawing, and commit at most once.
struct RecoveryPolicy {
    std::uint64_t interval_ticks{};
    unsigned points{},winning_faces{};
};
inline constexpr unsigned recovery_faces=1000;
struct RecoveryOpportunity {
    bool eligible{};
    unsigned health{},points{},winning_faces{};
};
inline constexpr RecoveryOpportunity recovery_opportunity(
        unsigned health,std::uint64_t eligible_ticks,RecoveryPolicy policy) noexcept {
    // No resurrection, no work on a fully recovered patient, no free treatment.
    // A zero interval, zero points or impossible probability is invalid.
    if(!health||health>=100||!policy.interval_ticks||!policy.points||
       policy.points>100||policy.winning_faces>=recovery_faces||
       !eligible_ticks||eligible_ticks%policy.interval_ticks)return {};
    const auto missing=100-health;
    return {true,health,policy.points<missing?policy.points:missing,policy.winning_faces};
}
struct RecoveryReceipt {
    bool valid{},success{};
    unsigned health_before{},health_after{},restored{};
};
inline constexpr RecoveryReceipt resolve_recovery(RecoveryOpportunity e,unsigned roll) noexcept {
    if(!e.eligible||!e.health||e.health>=100||!e.points||e.points>100-e.health||
       e.winning_faces>=recovery_faces||roll>=recovery_faces)return {};
    const bool success=roll<e.winning_faces;
    const auto restored=success?e.points:0u;
    return {true,success,e.health,e.health+restored,restored};
}

}
