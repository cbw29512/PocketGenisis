#pragma once
#include "annual_world_event.hpp"
#include "world_event_names.hpp"

namespace genesis::event_spectrum {
// Lab candidate only. This policy selects proposals; it never mutates a
// world, grants resources, causes casualties, or changes legacy schedules.
enum class Band : std::uint8_t { invalid, catastrophic, adverse, neutral, favorable, extraordinary };
enum class Severity : std::uint8_t { none, threat, severe, world_shattering };
enum class Family : std::uint8_t {
    invalid, asteroid, supervolcano, conqueror, black_death, influenza,
    climate, famine, geological, ecology, civilization,
    adverse, ordinary, favorable, prosperity, discovery, alien_artifact
};
struct Proposal {
    std::uint64_t year{},tick{};
    unsigned face{},conditional_face{};
    Band band{Band::invalid};
    Severity severity{Severity::none};
    Family family{Family::invalid};
};
constexpr Band band(unsigned face) noexcept {
    if(!face||face>1000)return Band::invalid;
    if(face<=10)return Band::catastrophic;
    if(face<=100)return Band::adverse;
    if(face<=900)return Band::neutral;
    if(face<=989)return Band::favorable;
    return Band::extraordinary;
}
// Conditional severity is a provisional game-design choice, not a
// historical frequency. It cannot by itself apply mortality or damage.
constexpr Proposal classify(unsigned face,unsigned conditional=0) noexcept {
    Proposal p{};p.face=face;p.band=band(face);
    if(p.band==Band::invalid)return {};
    if(p.band==Band::catastrophic) {
        if(!conditional||conditional>1000)return {};
        constexpr Family families[]{
            Family::asteroid,Family::supervolcano,Family::conqueror,
            Family::black_death,Family::influenza,Family::climate,
            Family::famine,Family::geological,Family::ecology,Family::civilization
        };
        p.conditional_face=conditional;p.family=families[face-1];
        p.severity=conditional<=10?Severity::world_shattering:
                   conditional<=100?Severity::severe:Severity::threat;
    }else if(face==1000) {
        if(!conditional||conditional>1000)return {};
        p.conditional_face=conditional;
        p.family=conditional<=10?Family::alien_artifact:Family::discovery;
    }else{
        if(conditional)return {};
        p.family=p.band==Band::adverse?Family::adverse:
                 p.band==Band::neutral?Family::ordinary:
                 p.band==Band::favorable?Family::favorable:Family::prosperity;
    }
    return p;
}
// Retain the existing world/year draw and calendar in this shadow policy.
// A separate seed/year domain isolates conditional selection; no new
// mutable RNG stream, no retry when a proposal cannot actually occur.
inline Proposal schedule(std::uint64_t seed,std::uint64_t year) noexcept {
    const auto legacy=annual_world::schedule(seed,year);
    if(!legacy.year)return {};
    const unsigned face=legacy.roll+1;
    unsigned conditional=0;
    if(face<=10||face==1000){
        Rng root{seed^UINT64_C(0x535045435452554d)};
        Rng draw{root.next()^year};
        std::uint32_t raw{};
        if(!draw.bounded(1000,raw))return {};
        conditional=raw+1;
    }
    auto p=classify(face,conditional);p.year=legacy.year;p.tick=legacy.tick;
    return p;
}
constexpr bool same(const Proposal& a,const Proposal& b) noexcept {
    return a.year==b.year&&a.tick==b.tick&&a.face==b.face&&
        a.conditional_face==b.conditional_face&&a.band==b.band&&
        a.severity==b.severity&&a.family==b.family;
}
}
