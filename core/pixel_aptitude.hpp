#pragma once
#include "rng.hpp"
#include <array>
#include <algorithm>

namespace genesis::aptitude {
// Separate immutable candidate adult potential from existing personality,
// learned skills, life stage, current health and local eligibility.
// No Citizen layout change until inheritance and persistence are qualified.
enum Attribute : std::uint8_t { strength,dexterity,constitution,intelligence,wisdom,charisma,attribute_count };
using Stats=std::array<std::uint8_t,attribute_count>;
inline bool valid(const Stats& s) noexcept {
    for(auto n:s)if(n<3||n>18)return false;
    return true;
}
inline Stats roll(Rng& rng) noexcept {
    Stats result{};
    for(auto& n:result){
        for(unsigned die=0;die<3;++die){
            std::uint32_t v{};rng.bounded(6,v);n+=static_cast<std::uint8_t>(v+1);
        }
    }
    return result;
}
// Mortal potential uses a separate seed domain; never consumes
// terrain, personality, conception or ordinary decision randomness.
inline Stats mortal_roll(std::uint64_t seed,std::uint64_t id) noexcept {
    if(id<3)return {}; // founders have no RPG attributes
    Rng stream{seed^UINT64_C(0x4150544954554445)};
    const auto domain=stream.next();
    Rng individual{domain^id};
    return roll(individual);
}
enum Activity : std::uint8_t {
    gather,hunt_melee,hunt_ranged,build,craft,farm,heal,research,art,
    contemplate,teach,lead,trade,activity_count
};
struct Affinity {Attribute primary,secondary;};
inline constexpr std::array<Affinity,activity_count> affinities{{
    {strength,constitution},{strength,dexterity},{dexterity,wisdom},
    {strength,intelligence},{dexterity,intelligence},{wisdom,constitution},
    {wisdom,intelligence},{intelligence,wisdom},{intelligence,dexterity},
    {wisdom,charisma},{charisma,intelligence},{charisma,wisdom},{charisma,intelligence}
}};
using Weights=std::array<std::uint16_t,activity_count>;
// Apply only after authoritative eligibility, local opportunity, survival
// and motivation have produced discretionary weights. Zero remains zero.
// 50..150% is a provisional preference range, not an action success bonus.
inline Weights bias(const Stats& s,const Weights& eligible) noexcept {
    Weights result{};
    if(!valid(s))return result;
    for(unsigned i=0;i<activity_count;++i){
        if(!eligible[i])continue;
        const auto a=affinities[i];
        const unsigned weighted=2u*s[a.primary]+s[a.secondary];
        const unsigned percent=50u+(weighted-9u)*100u/45u;
        const auto score=(std::uint32_t(eligible[i])*percent+50u)/100u;
        result[i]=static_cast<std::uint16_t>(std::clamp(score,1u,65535u));
    }
    return result;
}
}
