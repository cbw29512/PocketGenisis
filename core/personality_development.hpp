#pragma once
#include "personality_policy.hpp"
#include <algorithm>

namespace genesis::personality_development {
namespace p=personality_policy;
inline constexpr unsigned version=2,faces=100;
enum class Experience : std::uint8_t {
    wildlife_survival, warfare_survival, famine_survival, bereavement,
    career_milestone, sustained_work, parenthood, migration, recovery, disaster_survival, count
};
enum class Impact : std::uint8_t { personal, severe, civilization_shattering };
struct Policy {unsigned unchanged{},first_down_end{},first_up_end{},second_up_end{},cap{};};
inline constexpr Policy policy(Impact impact) noexcept {
    switch(impact){
    case Impact::personal:return {70,80,90,95,3};
    case Impact::severe:return {50,67,84,92,5};
    case Impact::civilization_shattering:return {20,47,74,87,10};
    default:return {};
    }
}
// Each admitted experience belongs to one actual living mortal and a
// committed source event. The event owner must deduplicate participation.
struct Exposure {
    std::uint64_t pixel_id{},event_id{},tick{},sequence{};
    Experience experience{};
    unsigned significance{}; // Qualified event strength, 1..100.
    bool verified_participation{};
    Impact impact{Impact::personal}; // Actual individual exposure, not event title.
};
struct State {
    std::uint64_t pixel_id{};
    p::Traits inherited{},developed{};
    std::uint64_t last_sequence{},last_tick{};
};
struct Pair {p::Trait first{},second{};};
inline constexpr Pair affected(Experience e) noexcept {
    using E=Experience;
    switch(e){
    case E::wildlife_survival:case E::warfare_survival:case E::disaster_survival:return {p::risk_tolerance,p::diligence};
    case E::famine_survival:return {p::diligence,p::compassion};
    case E::bereavement:return {p::sociability,p::risk_tolerance};
    case E::career_milestone:case E::sustained_work:return {p::diligence,p::curiosity};
    case E::parenthood:return {p::compassion,p::diligence};
    case E::migration:return {p::curiosity,p::risk_tolerance};
    case E::recovery:return {p::risk_tolerance,p::sociability};
    default:return {p::trait_count,p::trait_count};
    }
}
struct Receipt {
    bool valid{};
    Exposure source{};
    unsigned roll{}; // Zero-based internal d100.
    p::Traits before{},after{};
    p::Trait trait{p::trait_count};
    int requested_delta{},applied_delta{};
};
// Fictional impact-tier distributions. Neither the event nor severity
// forces a direction; actual clamped changes may be smaller.
inline Receipt resolve(const State& state,const Exposure& e,unsigned roll) noexcept {
    if(!p::valid(state.inherited)||!p::valid(state.developed)||
       state.pixel_id<3||e.pixel_id!=state.pixel_id||!e.verified_participation||
       !e.event_id||!e.tick||e.tick<state.last_tick||state.last_sequence==UINT64_MAX||
       e.sequence!=state.last_sequence+1||!e.significance||e.significance>100||
       unsigned(e.experience)>=unsigned(Experience::count)||roll>=faces)return {};
    const auto rules=policy(e.impact);
    if(!rules.cap)return {};
    Receipt r{true,e,roll,state.developed,state.developed};
    if(roll<rules.unchanged)return r;
    const auto traits=affected(e.experience);
    r.trait=roll<rules.first_up_end?traits.first:traits.second;
    const unsigned maximum=1+(e.significance-1)*rules.cap/100;
    // Subdivide the selected direction's faces to vary magnitude without
    // an extra draw. Significance caps the largest possible change.
    const bool first_down=roll<rules.first_down_end;
    const bool first_up=!first_down&&roll<rules.first_up_end;
    const bool second_up=!first_down&&!first_up&&roll<rules.second_up_end;
    const unsigned first=first_down?rules.unchanged:first_up?rules.first_down_end:
        second_up?rules.first_up_end:rules.second_up_end;
    const unsigned end=first_down?rules.first_down_end:first_up?rules.first_up_end:
        second_up?rules.second_up_end:faces;
    const int magnitude=1+int((roll-first)*maximum/(end-first));
    r.requested_delta=(first_down||(!first_up&&!second_up))?-magnitude:magnitude;
    const auto next=std::clamp(int(r.before[r.trait])+r.requested_delta,0,100);
    r.after[r.trait]=static_cast<std::uint8_t>(next);
    r.applied_delta=next-int(r.before[r.trait]);
    return r;
}
// Candidate transaction only. Actual live admission, source event uniqueness,
// checkpoint and evidence publication must be owned by the runtime caller.
inline Receipt advance(State& state,const Exposure& e,unsigned roll) noexcept {
    const auto r=resolve(state,e,roll);
    if(r.valid){state.developed=r.after;state.last_sequence=e.sequence;state.last_tick=e.tick;}
    return r;
}
}
