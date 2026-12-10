#pragma once
#include "annual_world_event.hpp"
#include "world_event_names.hpp"
#include "probability.hpp"
#include "event_magnitude.hpp"

namespace genesis::event_spectrum {
// Lab candidate only. This policy selects proposals; it never mutates a
// world, grants resources, causes casualties, or changes legacy schedules.
enum class Band : std::uint8_t { invalid, catastrophic, adverse, neutral, favorable, extraordinary };
enum class Severity : std::uint8_t {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    none=0, threat=1, severe=5, world_shattering=10
#else
    none, threat, severe, world_shattering
#endif
};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned conditional_faces=event_magnitude::faces;
constexpr bool conditional_required(unsigned face) noexcept {
    return (face>=1&&face<=100)||(face>=901&&face<=1000);
}
#else
inline constexpr unsigned conditional_faces=1000;
constexpr bool conditional_required(unsigned face) noexcept {return (face>=1&&face<=10)||face==1000;}
#endif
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
    // Zero means no catastrophic severity die was eligible.
    unsigned severity_face{};
};
constexpr Band band(unsigned face) noexcept {
    if(!face||face>1000)return Band::invalid;
    constexpr std::array<unsigned,5> counts{{10,90,800,89,11}};
    constexpr std::array<Band,5> outcomes{{Band::catastrophic,Band::adverse,
        Band::neutral,Band::favorable,Band::extraordinary}};
    std::size_t selected{};
    return probability::select_face<1000>(counts,face-1,selected)?
        outcomes[selected]:Band::invalid;
}
// Conditional severity is a provisional game-design choice, not a
// historical frequency. It cannot by itself apply mortality or damage.
constexpr bool severity_required(unsigned face,unsigned activation) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return face>=1&&face<=10&&activation==10;
#else
    (void)face;(void)activation;return false;
#endif
}
constexpr Proposal classify(unsigned face,unsigned conditional=0,unsigned severity_roll=0) noexcept {
    Proposal p{};p.face=face;p.band=band(face);
    if(p.band==Band::invalid)return {};
    if(severity_required(face,conditional)?(!severity_roll||severity_roll>10):severity_roll!=0)return {};
    p.severity_face=severity_roll;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(conditional_required(face)?(!conditional||conditional>conditional_faces):conditional!=0)return {};
    p.conditional_face=conditional;
    // Catastrophes require activation 10; 1–9 are Chronicle-only.
    p.severity=static_cast<Severity>(p.band==Band::catastrophic?severity_roll:conditional);
    constexpr Family families[]{
        Family::asteroid,Family::supervolcano,Family::conqueror,
        Family::black_death,Family::influenza,Family::climate,
        Family::famine,Family::geological,Family::ecology,Family::civilization
    };
    if(p.band==Band::catastrophic)p.family=families[face-1];
    else if(face==1000)p.family=conditional==10?Family::alien_artifact:Family::discovery;
    else p.family=p.band==Band::adverse?Family::adverse:
                  p.band==Band::neutral?Family::ordinary:
                  p.band==Band::favorable?Family::favorable:Family::prosperity;
#else
    if(p.band==Band::catastrophic) {
        if(!conditional||conditional>1000)return {};
        constexpr Family families[]{
            Family::asteroid,Family::supervolcano,Family::conqueror,
            Family::black_death,Family::influenza,Family::climate,
            Family::famine,Family::geological,Family::ecology,Family::civilization
        };
        p.conditional_face=conditional;p.family=families[face-1];
        constexpr std::array<unsigned,3> counts{{10,90,900}};
        constexpr std::array<Severity,3> outcomes{{Severity::world_shattering,
            Severity::severe,Severity::threat}};
        std::size_t selected{};
        if(!probability::select_face<1000>(counts,conditional-1,selected))return {};
        p.severity=outcomes[selected];
    }else if(face==1000) {
        if(!conditional||conditional>1000)return {};
        p.conditional_face=conditional;
        constexpr std::array<unsigned,2> counts{{10,990}};
        constexpr std::array<Family,2> outcomes{{Family::alien_artifact,Family::discovery}};
        std::size_t selected{};
        if(!probability::select_face<1000>(counts,conditional-1,selected))return {};
        p.family=outcomes[selected];
    }else{
        if(conditional)return {};
        p.family=p.band==Band::adverse?Family::adverse:
                 p.band==Band::neutral?Family::ordinary:
                 p.band==Band::favorable?Family::favorable:Family::prosperity;
    }
#endif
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
    if(conditional_required(face)){
        Rng root{seed^UINT64_C(0x535045435452554d)};
        Rng draw{root.next()^year};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        conditional=event_magnitude::roll(draw,true);
        if(!conditional)return {};
#else
        std::uint32_t raw{};
        if(!draw.bounded(conditional_faces,raw))return {};
        conditional=raw+1;
#endif
    }
    unsigned severity_roll=0;
    if(severity_required(face,conditional)){
        // Only activation ten gets an independent catastrophic severity D10.
        // Retain the published independent severity domain across revisions.
        Rng root{seed^UINT64_C(0x455854494e435431)};
        Rng draw{root.next()^year};
        severity_roll=event_magnitude::roll(draw,true);
        if(!severity_roll)return {};
    }
    auto p=classify(face,conditional,severity_roll);p.year=legacy.year;p.tick=legacy.tick;
    return p;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Nuclear catastrophe is a strictly narrower opportunity within the
// existing annual civilization family. Reuse all three canonical draws;
// never add a per-polity, per-soldier or per-war lottery. A candidate is
// not an actual event, and this predicate grants no technology, stock,
// authorization or physical consequences.
inline constexpr unsigned nuclear_opportunity_face=10;
constexpr bool nuclear_opportunity(const Proposal& p) noexcept {
    return p.face==nuclear_opportunity_face&&p.band==Band::catastrophic&&
        p.family==Family::civilization&&p.conditional_face==10&&
        p.severity_face==10&&p.severity==Severity::world_shattering;
}
// The eventual consequence owner must query the current canonical annual
// boundary; a saved proposal or a later tick cannot give another chance.
inline bool nuclear_opportunity_at(std::uint64_t seed,std::uint64_t tick) noexcept {
    if(!tick)return false;
    const auto p=schedule(seed,annual_world::year_at(tick));
    return p.year&&p.tick==tick&&nuclear_opportunity(p);
}
#endif
constexpr bool same(const Proposal& a,const Proposal& b) noexcept {
    return a.year==b.year&&a.tick==b.tick&&a.face==b.face&&
        a.conditional_face==b.conditional_face&&a.band==b.band&&
        a.severity==b.severity&&a.family==b.family&&a.severity_face==b.severity_face;
}
}
