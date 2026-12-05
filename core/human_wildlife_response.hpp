#pragma once
#include "human_wildlife_encounter.hpp"
#include "decision_probability.hpp"

namespace genesis::wildlife::human_response {
// Candidate response to an observed encounter, not a successful action.
// All flags must come from the authoritative action owner. No state mutation.
namespace decision=genesis::decision_probability;
using Encounter=human_encounter::Outcome;
enum Choice : std::uint8_t { retreat, observe, investigate, hunt, tame, count };
inline constexpr unsigned version=1,no_roll=decision::faces;
struct Context {
    human_encounter::Result encounter{};
    std::array<std::uint8_t,6> personality{};
    std::array<bool,count> available{};
    bool living_mortal{},protected_target{},immediate_danger{},animal_present{};
};
using Weights=decision::ChoiceWeights<count>;
using Distribution=decision::Distribution<count>;
struct Assessment {
    Weights inputs{};
    Distribution distribution{};
};
inline Assessment assess(const Context& c) noexcept {
    if(!c.living_mortal||c.protected_target||
       unsigned(c.encounter.species)>=species_count||
       unsigned(c.encounter.outcome)<=unsigned(Encounter::none)||
       unsigned(c.encounter.outcome)>unsigned(Encounter::exceptional))return {};
    for(auto trait:c.personality)if(trait>100)return {};
    const auto kind=c.encounter.outcome;
    const auto species=c.encounter.species;
    if(kind==Encounter::threat&&!human_encounter::dangerous(species))return {};
    if(kind==Encounter::hunt_opportunity&&!human_encounter::hunting_candidate(species))return {};
    if(kind==Encounter::taming_opportunity&&!human_encounter::taming_candidate(species))return {};
    Assessment a{};
    a.inputs.baseline={30,30,25,15,10};
    const auto curiosity=c.personality[0],compassion=c.personality[2],risk=c.personality[5];
    a.inputs.factor={decision::trait_factor(risk,false),100,
        decision::trait_factor(curiosity),decision::trait_factor(risk),
        decision::trait_factor(compassion)};
    a.inputs.eligible=c.available;
    // An actual immediate threat preempts discretionary actions. A retreat
    // request does not imply escape; the hazard resolver owns that outcome.
    if(c.immediate_danger){
        a.inputs.eligible.fill(false);
        a.inputs.eligible[retreat]=c.available[retreat];
    }else{
        // No direct interaction with an absent animal. Investigation of
        // observed tracks may remain possible when the animal has left.
        a.inputs.eligible[observe]=c.available[observe]&&c.animal_present;
        a.inputs.eligible[hunt]=c.available[hunt]&&c.animal_present&&
            kind==Encounter::hunt_opportunity&&human_encounter::hunting_candidate(species);
        a.inputs.eligible[tame]=c.available[tame]&&c.animal_present&&
            kind==Encounter::taming_opportunity&&human_encounter::taming_candidate(species);
    }
    a.distribution=decision::allocate(a.inputs);
    return a;
}
struct Receipt {
    bool valid{},rolled{};
    Choice choice{count};
    unsigned roll{no_roll};
    Assessment assessment{};
};
// Caller requests a personal die only when multiple positive choices exist.
// Retain exact weights and draw for future authoritative evidence; this
// transient receipt by itself is not a historical event.
inline Receipt choose(const Context& c,unsigned roll) noexcept {
    const auto a=assess(c);
    if(!a.distribution.valid)return {};
    unsigned active=0;std::size_t only=count;
    for(std::size_t k=0;k<count;++k)if(a.distribution.count[k]){++active;only=k;}
    if(active==1){
        if(roll!=no_roll)return {};
        return {true,false,static_cast<Choice>(only),no_roll,a};
    }
    std::size_t selected=count;
    if(!decision::select(a.distribution,roll,selected))return {};
    return {true,true,static_cast<Choice>(selected),roll,a};
}
}
