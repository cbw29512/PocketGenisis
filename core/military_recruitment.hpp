#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military recruitment belongs to the unified laboratory profile"
#endif
#include "polity_membership.hpp"
#include "decision_probability.hpp"

namespace genesis::military::recruitment {
// Owner-approved provisional inclination-based D100 policy. Calibrate
// after integrated trials; this is not an empirical recruitment rate.
// Individual consent is a D100 decision, not a deduction from risk tolerance
// or a government mandate; 0..100 faces is a caller-supplied policy, not a rate.
inline constexpr unsigned version=3;
inline constexpr std::uint64_t domain=UINT64_C(0x4D494C5245434432);
struct Policy {
    bool configured{};
    unsigned acceptance_faces{};
};
// Zero inclination refuses; the highest inclination still has a failure face.
// Keep the existing explicit policy interface and deterministic consent die.
inline constexpr Policy provisional_policy(unsigned inclination) noexcept {
    return inclination<=100?Policy{true,inclination<100?inclination:99u}:Policy{};
}
struct Consent {
    bool assessed{},accepted{};
    std::uint64_t pixel{},organization{},chair{},term_formed{},term_since{},tick{};
    unsigned face{},acceptance_faces{},effective_strength{},inclination{};
};
// A rejected or forged receipt must never become a ranked, consenting
// military candidate. This is an in-memory preflight, not a save-schema.
inline constexpr bool valid(const Consent& c) noexcept {
    if(!c.assessed)return !c.accepted&&!c.pixel&&!c.organization&&!c.chair&&
        !c.term_formed&&!c.term_since&&!c.tick&&!c.face&&
        !c.acceptance_faces&&!c.effective_strength&&!c.inclination;
    return c.pixel>=3&&c.organization&&c.chair&&c.term_formed&&
        c.term_formed<=c.term_since&&c.term_since<=c.tick&&
        c.face>=1&&c.face<=decision_probability::faces&&
        c.acceptance_faces<=decision_probability::faces&&
        c.effective_strength<=100&&c.inclination<=100&&
        c.accepted==(c.face<=c.acceptance_faces);
}
// A deterministic, side-effect-free consent probe. The current individual
// and actual chair term are the only sources of identity; using a separate
// domain preserves every pre-existing world and personality RNG stream.
// Calling twice in one term/tick returns the same face (no reroll fishing).
inline Consent decide(const World& w,const Citizen& applicant,
        const polity::AuthorityTerm& term,Policy policy) noexcept {
    if(!policy.configured||policy.acceptance_faces>decision_probability::faces||
       !term.organization||!term.chair||!term.formed||!term.since||
       term.formed>term.since||term.since>w.tick||
       !w.tick||applicant.id<3||!applicant.health||applicant.health>100||
       applicant.birth_tick>w.tick||biological_age_years(applicant,w.tick)<18||
       !valid_inclination(applicant.id,applicant.combat_inclination))return {};
    const unsigned strength=effective_score(applicant,applicant.strength,
                                             w.tick,Capability::strength);
    if(strength>100)return {};
    auto identity=capability::individual(w.seed,applicant.id,domain);
    Rng office{identity.next()^term.organization};
    // Mix each authority field through a separate SplitMix state. Raw XOR
    // would cancel since/formed when the term began at office creation.
    Rng chair{office.next()^term.chair};
    Rng started{chair.next()^term.since};
    // Consent is one stable individual decision per genuine chair term.
    // Report the current action tick, but do not offer another draw merely
    // because the same unwilling resident was asked again next tick.
    Rng decision{started.next()^term.formed};
    std::uint32_t face{};
    if(!decision.bounded(decision_probability::faces,face))return {};
    return {true,probability::succeeds_on<decision_probability::faces>(
               face,policy.acceptance_faces),
            applicant.id,term.organization,term.chair,term.formed,term.since,
            w.tick,face+1,
            policy.acceptance_faces,strength,applicant.combat_inclination};
}
// Select among already consenting, separately qualified candidates without
// inventing a strength multiplier, a recruitment quota or another dice roll.
// One stable comparison is enough for a bounded resident scan. An existing
// chair term may never compare candidates from different organizations/ticks.
inline bool preferred(const Consent& candidate,const Consent& incumbent) noexcept {
    if(!valid(candidate)||!candidate.accepted||!valid(incumbent))return false;
    if(!incumbent.assessed)return true;
    if(!incumbent.accepted||candidate.organization!=incumbent.organization||
       candidate.chair!=incumbent.chair||candidate.term_formed!=incumbent.term_formed||
       candidate.term_since!=incumbent.term_since||
       candidate.tick!=incumbent.tick||candidate.pixel==incumbent.pixel)return false;
    if(candidate.effective_strength!=incumbent.effective_strength)
        return candidate.effective_strength>incumbent.effective_strength;
    if(candidate.inclination!=incumbent.inclination)
        return candidate.inclination>incumbent.inclination;
    return candidate.pixel<incumbent.pixel;
}
} // namespace genesis::military::recruitment
