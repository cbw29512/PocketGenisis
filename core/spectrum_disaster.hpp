#pragma once
#include "world_event_spectrum.hpp"
#include "late_hazard_mortality.hpp"

namespace genesis::spectrum_disaster {
// Fictional owner-specified world-shattering asteroid mortality target.
// A single D1000 per exposed mortal, not an exact quota or a real-world
// impact model. Other severity/family parameters remain unqualified.
inline constexpr unsigned winning_faces=990;
inline constexpr std::uint64_t domain=UINT64_C(0x4449534153544552);
struct Row {
    std::uint64_t id{};
    std::uint16_t x{},y{},roll{};
    std::uint8_t before{},after{};
    bool protected_target{};
};
struct Batch {
    std::array<Row,descendant_capacity> rows{};
    std::size_t size{};
    std::uint64_t tick{};
};
constexpr bool admitted(const event_spectrum::Proposal& p) noexcept {
    return p.family==event_spectrum::Family::asteroid&&
           p.severity==event_spectrum::Severity::world_shattering;
}
inline unsigned draw(std::uint64_t seed,std::uint64_t year,std::uint64_t id) noexcept {
    Rng root{seed^domain}, event{root.next()^year}, actor{event.next()^id};
    std::uint32_t roll{};actor.bounded(probability::faces,roll);return roll;
}
inline bool apply(World& w,const event_spectrum::Proposal& p,
        const founder_policy::Sanctuary& sanctuary,Batch& batch) noexcept {
    if(batch.tick||batch.size||!admitted(p)||p.tick!=w.tick||
       !event_spectrum::same(p,event_spectrum::schedule(w.seed,p.year))||
       !founder_policy::valid(sanctuary)||sanctuary.columns!=1||sanctuary.rows!=1||
       w.descendant_count>w.descendants.size()||
       w.archive_count>w.archive.size()||w.descendant_count>w.archive.size()-w.archive_count||
       w.pregnancy_count>w.pregnancies.size())return false;
    // Preflight all actual living identities before any damage.
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(c.id<3||!c.health||c.health>100||c.birth_tick>w.tick||c.x>=width||c.y>=height||
           (i&&w.descendants[i-1].id>=c.id))return false;
    }
    hazard_death::HazardFatalities proof{};
    bool fatal=false;
    batch.tick=w.tick;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        const bool protected_target=founder_policy::protected_citizen(c,w.tick,true)||
            founder_policy::contains(sanctuary,c.x,c.y);
        const auto roll=protected_target?probability::faces:draw(w.seed,p.year,c.id);
        auto& row=batch.rows[batch.size++];
        row={c.id,c.x,c.y,static_cast<std::uint16_t>(roll),c.health,c.health,protected_target};
        if(!protected_target&&probability::succeeds(roll,winning_faces)){
            // All lethal transitions use the existing attribution and
            // archive owner. No second life cycle, heal or conception.
            if(!proof.apply(w,i,p.year,injury::Source::disaster,c.health,true,&sanctuary))
                return false;
            row.after=0;fatal=true;
        }
    }
    return !fatal||hazard_death::finalize_late(w,proof);
}
}
