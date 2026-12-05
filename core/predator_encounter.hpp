#pragma once
#include "injury.hpp"
#include <cstdint>
#include <algorithm>
namespace genesis::hazards {
// Pure candidate. Caller supplies validated local exposure and dedicated RNG
// draws; no legacy world mutation or automatic death/archive classification.
enum class Predator : std::uint8_t { wolf,bear };
enum class Outcome : std::uint8_t { invalid,none,avoided,escaped,injured,fatal };
struct Exposure {
    Predator predator{};
    unsigned animals{};
    bool same_tile{},protected_shelter{},immortal{};
    unsigned health{};
    unsigned vulnerability_pct{100},protection_pct{100};
};
struct Policy { unsigned attack_bp{},escape_bp{},min_damage{},max_damage{}; };
struct Rolls { unsigned attack{},escape{},damage{}; };
struct Result {
    Outcome outcome{Outcome::invalid};
    unsigned damage{},health_after{},attack_bp{};
    bool survivor_milestone{};
};
inline bool valid(Policy p) noexcept {
    return p.attack_bp<=10000&&p.escape_bp<=10000&&p.min_damage>0&&
        p.min_damage<=p.max_damage&&p.max_damage<=100;
}
inline Result resolve(Exposure e,Policy p,Rolls r) noexcept {
    if(!valid(p)||unsigned(e.predator)>unsigned(Predator::bear)||e.animals>64||
       !e.health||e.health>100||e.vulnerability_pct>300||e.protection_pct>100||
       r.attack>=10000||r.escape>=10000||r.damage>=10000)return {};
    Result out{Outcome::none,0,e.health,0,false};
    if(!e.animals||!e.same_tile||e.protected_shelter)return out;
    // Provisional bounded weighting: group size raises exposure, not damage.
    const auto group=100u+25u*(std::min(e.animals,5u)-1u);
    out.attack_bp=static_cast<unsigned>(std::min<std::uint64_t>(10000,
        std::uint64_t(p.attack_bp)*group*e.vulnerability_pct*e.protection_pct/1000000u));
    if(r.attack>=out.attack_bp){out.outcome=Outcome::avoided;return out;}
    if(r.escape<p.escape_bp){out.outcome=Outcome::escaped;out.survivor_milestone=!e.immortal;return out;}
    const auto requested=p.min_damage+(p.max_damage-p.min_damage+1)*r.damage/10000;
    const auto hit=injury::resolve({injury::Source::wildlife,e.health,requested,e.immortal,false});
    out.damage=hit.damage;
    out.health_after=hit.health_after;
    out.outcome=out.health_after?Outcome::injured:Outcome::fatal;
    out.survivor_milestone=out.health_after&&!e.immortal;
    return out;
}
}
