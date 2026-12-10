#pragma once
#include "military_readiness.hpp"
#include "polity_hostility_state.hpp"
#include "military_recruitment.hpp"
#include "event_magnitude.hpp"

namespace genesis::military::escalation {
// Provisional rare annual opportunity, conditional on actual recent
// violence. This is a preflight, NOT a declaration or a war receipt.
// No automatic war before the consequence/chronicle owner is connected.
inline constexpr unsigned version=1,minimum_pulses=2,maximum_gate_faces=10;
inline constexpr std::uint64_t domain=UINT64_C(0x5741525245564945);
struct Assessment {
    bool eligible{},compact{},accepted{};
    std::uint64_t tick{},incident{},aggressor{},defender{},chair{};
    unsigned willingness_faces{},willingness_roll{},gate_faces{},gate_roll{};
    contest::Result proposed{};
    unsigned severity{};
};
inline constexpr unsigned opportunity_faces(std::uint64_t pulses,bool compact) noexcept {
    if(pulses<minimum_pulses)return 0;
    const auto base=unsigned(std::min<std::uint64_t>(pulses,maximum_gate_faces));
    return compact?std::max(1u,base/2):base;
}
// The latest injured party's actual current government may consider a
// response. An old incident or a replaced physical identity is not a
// fresh political opportunity. No fabricated opponent or force.
inline Assessment assess(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const equipment::Book& stock,unsigned a,unsigned b,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||w.tick%ticks_per_year||a>=construction::store_count||
       b>=construction::store_count||a>=b)return {};
    const auto& incident=farms.hostility[food_barter::pair_index(a,b)];
    if(!polity_hostility::valid(farms.hostility,w.tick)||incident.pulses<minimum_pulses||
       incident.tick>=w.tick||w.tick-incident.tick>ticks_per_year)return {};
    const auto& first=food_council::at(farms,a);
    const auto& second=food_council::at(farms,b);
    if(first.store!=incident.first||second.store!=incident.second)return {};
    const auto& initiator=incident.actor_polity==first.store?second:first;
    const auto& target=incident.actor_polity==first.store?first:second;
    const auto* chair=live_citizen(w,initiator.chair);
    if(!chair||!target.chair)return {};
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,*chair,
        initiator.store,sanctuary);
    if(!term.organization||!mandate::for_term(farms,term))return {};
    const auto own=readiness::capture(w,knowledge,sites,farms,homes,stock,
        initiator.store,sanctuary,0,nullptr,true);
    const auto other=readiness::capture(w,knowledge,sites,farms,homes,stock,
        target.store,sanctuary,0,nullptr,true);
    if(!own.valid||!own.ready||!own.strength||!other.valid)return {};
    const auto willingness=recruitment::provisional_policy(chair->combat_inclination);
    if(!willingness.configured)return {};
    Assessment out{};
    out.eligible=true;out.tick=w.tick;out.incident=incident.event;
    out.aggressor=initiator.store;out.defender=target.store;out.chair=chair->id;
    out.compact=food_council::active_compact(w,knowledge,sites,farms,a,b,sanctuary);
    out.willingness_faces=willingness.acceptance_faces;
    out.gate_faces=opportunity_faces(incident.pulses,out.compact);
    // Stable incident and office decision domains. Re-evaluation cannot
    // improve a refusal; ordinary shared world RNG is untouched.
    auto identity=capability::individual(w.seed,chair->id,domain);
    Rng pair{identity.next()^incident.event};Rng office{pair.next()^term.since};
    Rng generation{office.next()^term.formed};Rng year{generation.next()^(w.tick/ticks_per_year)};
    std::uint32_t face{};
    if(!year.bounded(decision_probability::faces,face))return {};
    out.willingness_roll=face+1;
    if(!probability::succeeds_on<decision_probability::faces>(face,out.willingness_faces))return out;
    if(!year.bounded(contest::faces,face))return {};
    out.gate_roll=face+1;
    if(!probability::succeeds_on<contest::faces>(face,out.gate_faces))return out;
    // Only a proposed deterministic result. The future atomic war owner
    // must revalidate this snapshot, reserve history and apply real effects.
    out.proposed=contest::resolve(w.seed,incident.event,own.side(),other.side());
    if(out.proposed.outcome!=contest::Outcome::contested&&
       out.proposed.outcome!=contest::Outcome::uncontested)return {};
    out.severity=event_magnitude::roll(year,true);
    if(!out.severity)return {};
    out.accepted=true;return out;
}
}
