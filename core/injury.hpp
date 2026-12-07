#pragma once
#include <array>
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

// An admitted injury draws one D10 severity (1..10). The actual
// operating medical capability selects a row; no calendar or discovery bonus.
// Tables are configuration, not persisted per-Pixel copies.
struct RecoveryPolicy {
    std::uint64_t duration_ticks{};
    unsigned winning_faces{}; // D1000: 0..999 winning faces
};
inline constexpr unsigned severity_faces=10,recovery_faces=1000;
// A legacy D1000 damage draw contains a uniform D10 coarse face and
// a uniform D100 fine face. Expose severity only for actual applied injury.
// This preserves all existing damage arithmetic and random stream identity.
inline constexpr unsigned severity_from_damage(unsigned raw,unsigned applied) noexcept {
    return applied&&raw<1000?1+raw/100:0;
}
using RecoveryRow=std::array<RecoveryPolicy,severity_faces>;
inline constexpr bool valid_recovery_policy(RecoveryPolicy policy) noexcept {
    return policy.duration_ticks&&policy.winning_faces<recovery_faces;
}
inline constexpr RecoveryPolicy recovery_policy(const RecoveryRow& row,unsigned severity) noexcept {
    if(!severity||severity>severity_faces)return {};
    const auto policy=row[severity-1];
    return valid_recovery_policy(policy)?policy:RecoveryPolicy{};
}
// One scheduled assessment per admitted episode, not a repeated per-tick roll.
// Caller persists the selected policy, due time and consumed-attempt state.
// No health changes or automatic retry/death on a failed recovery roll.
struct RecoveryOpportunity {
    bool eligible{};
    unsigned health{},wound_points{},winning_faces{};
};
inline constexpr RecoveryOpportunity recovery_opportunity(unsigned health,unsigned wound_points,
        std::uint64_t elapsed_ticks,RecoveryPolicy policy,bool already_assessed=false) noexcept {
    if(!health||health>=100||!wound_points||wound_points>100||
       !valid_recovery_policy(policy)||already_assessed||
       elapsed_ticks<policy.duration_ticks)return {};
    const auto missing=100-health;
    return {true,health,wound_points<missing?wound_points:missing,policy.winning_faces};
}
struct RecoveryReceipt {
    bool valid{},success{};
    unsigned health_before{},health_after{},restored{};
};
inline constexpr RecoveryReceipt resolve_recovery(RecoveryOpportunity e,unsigned roll) noexcept {
    if(!e.eligible||!e.health||e.health>=100||!e.wound_points||
       e.wound_points>100-e.health||e.winning_faces>=recovery_faces||
       roll>=recovery_faces)return {};
    const bool success=roll<e.winning_faces;
    const auto restored=success?e.wound_points:0u;
    return {true,success,e.health,e.health+restored,restored};
}

}
