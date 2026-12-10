#pragma once
#include "military_escalation.hpp"
#include "local_conflict_consequence.hpp"
#include "personality_live_candidate.hpp"
#include "personality_event_replay.hpp"

namespace genesis::military::war {
inline constexpr unsigned version=1;
// Reserve the upper half of the local-conflict payload namespace for
// strategic events. This also orders late wounds after local encounters.
inline constexpr std::uint64_t war_bit=UINT64_C(1)<<61;
inline constexpr std::uint64_t event_id(std::uint64_t incident) noexcept {
    return (incident&~(war_bit-1))==local_conflict::event_namespace&&
        (incident&(war_bit-1))?incident|war_bit:0;
}
inline constexpr std::uint64_t casualty_domain=UINT64_C(0x5741524341533031);
inline constexpr std::uint64_t desertion_domain=UINT64_C(0x5741524445533031);
struct Row {
    readiness::Member member{};
    service::Grade grade{};
    unsigned winning_faces{},roll{},severity{},condition_after{};
    std::uint64_t duty_before{},duty_after{};
    unsigned desertion_faces{},desertion_roll{};
    bool deserted{};
    injury::Receipt hit{};
    personality_development::Receipt experience{};
};
// Provisional game-balance parameters only; not historical casualty rates.
// D100 individual opportunity, affected by personality and side outcome.
// Both sides retain a nonzero injury chance; no guaranteed casualty.
inline constexpr unsigned casualty_faces(unsigned severity,bool winner,unsigned risk) noexcept {
    if(!severity||severity>10||risk>100)return 0;
    const int base=int(severity)*(winner?1:2);
    return unsigned(std::clamp(base+(int(risk)-50)/10,1,99));
}
// The D10 local severity is passed to the existing wound API. That API
// expects a legacy zero-based thousand-coordinate: encode its tier
// without rolling a redundant D1000 or an extra detail die.
inline constexpr unsigned raw_damage(unsigned severity) noexcept {
    return severity>=1&&severity<=10?(severity-1)*100:1000;
}
inline constexpr unsigned desertion_faces(unsigned severity,unsigned risk,unsigned diligence) noexcept {
    if(!severity||severity>10||risk>100||diligence>100)return 0;
    // Provisional event severity with existing symmetric trait factors.
    return std::clamp(severity*(150-risk)*(150-diligence)/10000,1u,99u);
}
inline bool plan_member(const World& w,const readiness::Member& m,
        const escalation::Assessment& a,std::uint64_t event,Row& row) noexcept {
    row={};
    const auto* c=live_citizen(w,m.pixel);
    if(!a.accepted||a.tick!=w.tick||!event||event!=event_id(a.incident)||
       !a.severity||a.severity>10||!c||!m.strength||m.health!=c->health||
       !c->health||c->health>100||!valid_military_service(*c,w.tick)||
       c->military_service.status!=service::Status::active||
       c->military_service.organization!=m.organization||
       c->military_service.terms!=m.term||
       service::current_asset(c->military_service)!=m.asset||
       (m.organization!=a.aggressor&&m.organization!=a.defender)||
       founder_policy::protected_citizen(*c,w.tick,true)||
       !personality_policy::valid(c->personality))return false;
    if(m.condition<=1||m.condition>100||c->military_service.duty==UINT64_MAX||
       !portable::ration_ready(*c,w.tick)||m.food!=c->carried.food||m.water!=c->carried.water||
       m.food_until!=c->carried.food_until||m.water_source!=c->carried.water_source_plus_one||
       m.water_burden!=c->carried.water_source_burden)return false;
    row.member=m;row.grade=c->military_service.grade;
    row.condition_after=m.condition-1;
    row.duty_before=c->military_service.duty;row.duty_after=row.duty_before+1;
    // An uncontested outcome does not invent an opposing force.
    if(a.proposed.outcome==contest::Outcome::contested){
        row.winning_faces=casualty_faces(a.severity,m.organization==a.proposed.winner,
            c->personality[personality_policy::risk_tolerance]);
        Rng root{w.seed^casualty_domain};Rng conflict{root.next()^event};
        Rng individual{conflict.next()^c->id};
        std::uint32_t face{};
        if(!individual.bounded(decision_probability::faces,face))return false;
        row.roll=face+1;
        if(row.roll<=row.winning_faces){
            row.severity=event_magnitude::roll(individual,true);
            if(!event_magnitude::valid(row.severity,true))return false;
        }
    }else if(a.proposed.outcome!=contest::Outcome::uncontested)return false;
    // Only an admitted individual exposure receives local D10 severity.
    // A second global D10 belongs to a qualified broader world event,
    // never to routine individual injuries.
    row.hit=injury::resolve({injury::Source::warfare,c->health,10*row.severity,false,false});
    if(row.hit.outcome==injury::Outcome::invalid)return false;
    // Mutually exclusive initial outcomes: injured and fatal participants
    // cannot also be counted as deserters in the same event.
    if(!row.hit.damage&&a.proposed.outcome==contest::Outcome::contested){
        row.desertion_faces=desertion_faces(a.severity,
            c->personality[personality_policy::risk_tolerance],
            c->personality[personality_policy::diligence]);
        Rng root{w.seed^desertion_domain};Rng conflict{root.next()^event};
        Rng individual{conflict.next()^c->id};std::uint32_t face{};
        if(!individual.bounded(decision_probability::faces,face))return false;
        row.desertion_roll=face+1;row.deserted=row.desertion_roll<=row.desertion_faces;
    }
    if(row.hit.health_after){
        namespace d=personality_development;
        if(c->personality_sequence==UINT64_MAX)return false;
        const d::Exposure exposure{c->id,event,w.tick,c->personality_sequence+1,
            d::Experience::warfare_survival,a.severity*10,true,
            row.severity>=5?d::Impact::severe:d::Impact::personal};
        row.experience=d::resolve(d::project(*c),exposure,d::event_roll(w.seed,c->id,event));
        if(!row.experience.valid)return false;
    }
    return true;
}
}
