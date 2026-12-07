#pragma once
#include "local_conflict_consequence.hpp"
#if !defined(PG_INHERITED_STRENGTH_PROBE) || !defined(PG_INHERITED_ENDURANCE_PROBE) || !defined(PG_INHERITED_CONSTITUTION_PROBE)
#error "Two-party conflict candidate requires actual inherited capability scores"
#endif

namespace genesis::local_conflict::exchange {
// Abstract game outcomes after a qualified mutual escalation, never a
// separate combat opportunity. Policy is explicit and not calibrated.
inline constexpr unsigned version=1;
inline constexpr std::uint64_t domain=UINT64_C(0x434f4e4645584332);
struct Rules {
    unsigned baseline_faces{},maximum_shift{},maximum_damage{};
};
inline constexpr bool valid(Rules p) noexcept {
    return p.baseline_faces>0&&p.baseline_faces<faces&&
           p.maximum_shift<p.baseline_faces&&p.maximum_shift<faces-p.baseline_faces&&
           p.maximum_damage>0&&p.maximum_damage<=100;
}
struct Side {
    std::uint64_t id{};
    unsigned strength{},endurance{},constitution{},health{};
    unsigned score{},winning_faces{},hit_roll{no_gate},damage_roll{no_gate};
    unsigned after{},damage{};
};
struct Result {
    std::uint64_t tick{},event{};
    Rules rules{};
    std::array<Side,2> sides{}; // canonical ascending IDs, never actor priority
};
inline bool describe(const Citizen& c,std::uint64_t tick,Side& side) noexcept {
    if(c.strength>100||c.endurance>100||c.constitution>100||!c.health||c.health>100)
        return false;
    side.id=c.id;side.health=side.after=c.health;
    side.strength=effective_score(c,c.strength,tick,Capability::strength);
    side.endurance=effective_score(c,c.endurance,tick,Capability::endurance);
    side.constitution=effective_score(c,c.constitution,tick,Capability::constitution);
    if(side.strength>100||side.endurance>100||side.constitution>100)return false;
    // Provisional equal weighting of existing effective attributes and
    // current health. No extra aggression or permanent combat stat.
    side.score=(side.strength+side.endurance+side.constitution+side.health)/4;
    return true;
}
// The resource owner establishes mutual escalation first. This pure
// candidate rechecks the live pair; it cannot debit stock or mutate health.
inline bool resolve(const World& w,const Pair& pair,const Rules& rules,
                    const founder_policy::Sanctuary* sanctuary,Result& out) noexcept {
    out={};
    if(!valid(rules)||!w.tick||w.tick>(UINT64_MAX-tile_groups)/tile_groups||
       pair.actor<3||pair.other<3||pair.actor==pair.other||
       pair.x>=width||pair.y>=height||unsigned(pair.resource)>1||
       pair.claimant_count<2||pair.claimant_count>w.descendant_count||
       w.descendant_count>w.descendants.size()||
       (sanctuary&&!founder_policy::valid(*sanctuary)))return false;
    const auto lo=std::min(pair.actor,pair.other),hi=std::max(pair.actor,pair.other);
    const auto* a=live_citizen(w,lo);const auto* b=live_citizen(w,hi);
    Resource ar{},br{};
    if(!a||!b||!claim(w,*a,ar,sanctuary)||!claim(w,*b,br,sanctuary)||
       ar!=pair.resource||br!=pair.resource||a->x!=pair.x||a->y!=pair.y||
       b->x!=pair.x||b->y!=pair.y)return false;
    Result result{};result.tick=w.tick;result.rules=rules;
    result.event=w.tick*tile_groups+2*(std::uint64_t(pair.y)*width+pair.x)+
        unsigned(pair.resource)+1;
    if(!describe(*a,w.tick,result.sides[0])||!describe(*b,w.tick,result.sides[1]))return false;
    // Private canonical pair domain: reversing caller order changes neither
    // participant's odds nor draws. Both outcomes use pre-event health.
    Rng x{w.seed^domain};Rng y{x.next()^result.event};
    Rng z{y.next()^lo};Rng root{z.next()^hi};
    const auto shared=root.next();
    for(unsigned i=0;i<2;++i){
        auto& s=result.sides[i];const auto& other=result.sides[1-i];
        const int delta=int(other.score)-int(s.score);
        const int shift=delta*int(rules.maximum_shift)/100;
        s.winning_faces=unsigned(int(rules.baseline_faces)+shift);
        Rng rng{shared^s.id};std::uint32_t die{};
        rng.bounded(faces,die);s.hit_roll=die;
        if(die>=s.winning_faces)continue;
        rng.bounded(faces,die);s.damage_roll=die;
        const auto injury_result=injury::resolve({injury::Source::violence,s.health,
            1+die*rules.maximum_damage/faces,false,false});
        s.damage=injury_result.damage;s.after=injury_result.health_after;
    }
    out=result;return true;
}
}
