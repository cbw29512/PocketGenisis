#pragma once
#include "wildlife.hpp"
#include "probability.hpp"

namespace genesis::wildlife::human_encounter {
// Pure proposal layer. No mutation, new saved state, or rewards.
// The caller must supply actual local counts and one admitted annual scope.
// A protected settlement is one scope for the entire settlement, not a Pixel.
enum class Scope : std::uint8_t { wilderness, protected_settlement, eden };
enum class Outcome : std::uint8_t {
    invalid, none, peaceful_observation, tracks, behavior_observation,
    animal_departure, retreat, threat, hunt_opportunity,
    learning_opportunity, taming_opportunity, exceptional
};
struct Exposure {
    Scope scope{};
    std::array<std::uint16_t,species_count> animals{};
    // For wilderness, actual local wild tile counts. For a settlement,
    // actual accessible surrounding habitat, not animals spawned in town.
    bool admitted_annual_scope{};
};
struct Opportunity {
    bool valid{};
    unsigned total_animals{},winning_faces{};
};
inline constexpr unsigned gate_faces=1000,outcome_faces=100;
inline Opportunity opportunity(const Exposure& e) noexcept {
    if(unsigned(e.scope)>unsigned(Scope::eden))return {};
    unsigned total=0;
    for(auto count:e.animals){
        if(count>group_limit)return {};
        total+=count;
    }
    if(!e.admitted_annual_scope||e.scope==Scope::eden||!total)
        return {true,total,0};
    // One winning face per local animal in wilderness, no per-species
    // independent gate. The entire settlement shares one rare gate.
    return {true,total,e.scope==Scope::protected_settlement?1u:
        std::min(total,gate_faces)};
}
inline constexpr bool dangerous(Species s) noexcept {
    return s==wolf||s==bear||s==boar||s==cattle;
}
inline constexpr bool taming_candidate(Species s) noexcept {
    return s==wolf||s==rabbit||s==cattle||s==chicken;
}
inline constexpr bool hunting_candidate(Species s) noexcept {
    // Existing conserved harvest supports the five prey species only.
    return s<wolf;
}
struct Result {
    Outcome outcome{Outcome::invalid};
    Species species{species_count};
};
// Gate is d1000, species ticket is bounded by actual total stock, outcome
// is d100. The caller draws the latter two only after an admitted gate.
// Proposals do not imply successful action or guarantee an exceptional event.
inline Result resolve(const Exposure& e,unsigned gate_roll,
                      unsigned species_ticket,unsigned outcome_roll) noexcept {
    const auto p=opportunity(e);
    if(!p.valid||gate_roll>=gate_faces)return {};
    if(gate_roll>=p.winning_faces)return {Outcome::none,species_count};
    if(species_ticket>=p.total_animals||outcome_roll>=outcome_faces)return {};
    std::size_t k=0;
    while(k<species_count&&species_ticket>=e.animals[k]){
        species_ticket-=e.animals[k];++k;
    }
    if(k==species_count)return {};
    const auto s=static_cast<Species>(k);
    // Provisional encounter categories, not calibrated injury probabilities.
    // Threats are handed to the existing predator/shared injury path later.
    // A rabbit never receives the dangerous-species threat category.
    constexpr std::array<unsigned,10> faces{{15,10,10,10,20,10,10,10,4,1}};
    const std::array<Outcome,10> outcomes{{
        dangerous(s)?Outcome::threat:Outcome::animal_departure,
        Outcome::retreat,
        hunting_candidate(s)?Outcome::hunt_opportunity:Outcome::animal_departure,
        Outcome::animal_departure,Outcome::peaceful_observation,
        Outcome::learning_opportunity,Outcome::tracks,Outcome::behavior_observation,
        taming_candidate(s)?Outcome::taming_opportunity:Outcome::behavior_observation,
        Outcome::exceptional
    }};
    std::size_t category{};
    if(!probability::select_face<outcome_faces>(faces,outcome_roll,category))return {};
    const auto out=outcomes[category];
    return {out,s};
}
}
