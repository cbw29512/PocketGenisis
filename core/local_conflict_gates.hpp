#pragma once
#include "rng.hpp"
#include "probability.hpp"

namespace genesis::local_conflict::gates {
// Context comes from actual encounter, relationship, resource, technology
// and event owners. Signed modifiers are D1000 winning-face units.
inline constexpr unsigned version=1,faces=probability::faces,no_draw=faces;
inline constexpr std::uint64_t domain=UINT64_C(0x434f4e4647415432);
struct Delta {std::int32_t dispute{},escalation{};};
struct Context {
    bool eligible{};
    Delta personality{},relationship{},scarcity{},technology{},world_event{};
};
struct Thresholds {unsigned dispute{},escalation{};};
inline constexpr unsigned clamp(std::int64_t value) noexcept {
    return value<=0?0u:value>=faces?faces:static_cast<unsigned>(value);
}
inline constexpr Thresholds thresholds(const Context& c) noexcept {
    if(!c.eligible)return {};
    // Sum before clamping so opposite signed modifiers cancel exactly.
    return {clamp(1+std::int64_t(c.personality.dispute)+c.relationship.dispute+
                  c.scarcity.dispute+c.technology.dispute+c.world_event.dispute),
            clamp(1+std::int64_t(c.personality.escalation)+c.relationship.escalation+
                  c.scarcity.escalation+c.technology.escalation+c.world_event.escalation)};
}
struct Receipt {
    Context inputs{};
    Thresholds limits{};
    unsigned first{no_draw},second{no_draw};
    bool disputed{},escalated{};
};
inline constexpr unsigned joint_winning_pairs(Thresholds p) noexcept {
    return p.dispute<=faces&&p.escalation<=faces?p.dispute*p.escalation:0;
}
// Caller owns real contact admission and unique event ID. Private domain
// and canonical pair ordering preserve unrelated simulation streams.
inline bool evaluate(std::uint64_t seed,std::uint64_t event,std::uint64_t a,
                     std::uint64_t b,const Context& c,Receipt& out) noexcept {
    out={};
    if(!event||a<3||b<3||a==b)return false;
    Receipt r{};r.inputs=c;r.limits=thresholds(c);
    if(!r.limits.dispute){out=r;return true;}
    const auto lo=a<b?a:b,hi=a<b?b:a;
    Rng x{seed^domain};Rng y{x.next()^event};Rng z{y.next()^lo};
    Rng rng{z.next()^hi};
    std::uint32_t die{};
    if(!rng.bounded(faces,die))return false;
    r.first=die;r.disputed=probability::succeeds(die,r.limits.dispute);
    if(r.disputed&&r.limits.escalation){
        if(!rng.bounded(faces,die))return false;
        r.second=die;r.escalated=probability::succeeds(die,r.limits.escalation);
    }
    out=r;return true;
}
}
