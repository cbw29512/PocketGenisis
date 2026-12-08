#pragma once
#include "rng.hpp"
#include "probability.hpp"
#include <utility>

namespace genesis::military::contest {
// Abstract civilization-simulation contest specified by the owner.
// No tactical simulation, casualty inference, declaration or force creation.
// The future authority owner must admit a real, unique conflict and supply
// a snapshot of conserved and qualified aggregate strength for both sides.
inline constexpr unsigned version=1,faces=probability::faces;
inline constexpr std::uint64_t domain=UINT64_C(0x574152434f4e5431);
inline constexpr std::uint64_t max_strength=UINT64_MAX/faces;
struct Side {std::uint64_t polity{},strength{};};
enum class Outcome : std::uint8_t { invalid,no_contest,uncontested,contested };
struct Result {
    Outcome outcome{};
    Side a{},b{}; // canonical ascending polity IDs
    unsigned roll_a{},roll_b{},tie_roll{}; // zero means no draw
    std::uint64_t product_a{},product_b{},winner{};
};
inline Result resolve(std::uint64_t seed,std::uint64_t conflict,Side a,Side b) noexcept {
    if(!conflict||!a.polity||!b.polity||a.polity==b.polity||
       a.strength>max_strength||b.strength>max_strength)return {};
    if(a.polity>b.polity)std::swap(a,b);
    Result r{};r.a=a;r.b=b;
    if(!a.strength&&!b.strength){r.outcome=Outcome::no_contest;return r;}
    if(!a.strength||!b.strength){
        r.outcome=Outcome::uncontested;r.winner=a.strength?a.polity:b.polity;return r;
    }
    Rng d{seed^domain};Rng e{d.next()^conflict};
    Rng first{e.next()^a.polity};Rng random{first.next()^b.polity};
    std::uint32_t ra{},rb{};
    if(!random.bounded(faces,ra)||!random.bounded(faces,rb))return {};
    r.roll_a=ra+1;r.roll_b=rb+1;
    r.product_a=a.strength*r.roll_a;r.product_b=b.strength*r.roll_b;
    if(r.product_a==r.product_b){
        std::uint32_t tie{};
        if(!random.bounded(2,tie))return {};
        r.tie_roll=tie+1;r.winner=tie?b.polity:a.polity;
    }else r.winner=r.product_a>r.product_b?a.polity:b.polity;
    r.outcome=Outcome::contested;return r;
}
}
