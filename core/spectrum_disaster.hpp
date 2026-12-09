#pragma once
#include "world_event_spectrum.hpp"
#include "late_hazard_mortality.hpp"
#include "personality_parenthood.hpp"
#include <algorithm>

namespace genesis::spectrum_disaster {
// Fictional owner-specified world-shattering asteroid mortality target.
// A single D1000 per exposed mortal, not an exact quota or a real-world
// impact model. Other severity/family parameters remain unqualified.
inline constexpr unsigned winning_faces=990;
inline constexpr unsigned personality_version=1;
// Derive significance from the already admitted direct lethal exposure,
// not from a new probability or from mere existence in the same year.
inline constexpr unsigned survivor_significance=winning_faces/10;
inline constexpr std::uint64_t personality_tag=UINT64_C(1)<<62;
namespace development=personality_development;
inline constexpr std::uint64_t domain=UINT64_C(0x4449534153544552);
struct Row {
    std::uint64_t id{};
    std::uint16_t x{},y{},roll{};
    std::uint8_t before{},after{};
    bool protected_target{};
    development::Receipt experience{};
};
struct Batch {
    std::array<Row,descendant_capacity> rows{};
    std::size_t size{};
    std::uint64_t tick{};
};
// The existing delivery owner may accept a second, distinct experience on
// this tick only if the immediately preceding sequence is this real disaster
// survivor receipt. No persistent duplicate state; no additional RNG.
inline bool prior_disaster(const void* context,const Citizen& c,std::uint64_t tick) noexcept {
    const auto& batch=*static_cast<const Batch*>(context);
    if(batch.tick!=tick)return false;
    const auto end=batch.rows.begin()+batch.size;
    const auto at=std::lower_bound(batch.rows.begin(),end,c.id,
        [](const Row& row,std::uint64_t id) noexcept{return row.id<id;});
    return at!=end&&at->id==c.id&&at->experience.valid&&
        at->experience.source.sequence==c.personality_sequence&&
        at->experience.after==c.personality;
}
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
       w.pregnancy_count>w.pregnancies.size()||!p.year||p.year>=personality_tag)return false;
    // Preflight all actual living identities before any damage.
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(c.id<3||!c.health||c.health>100||c.birth_tick>w.tick||c.x>=width||c.y>=height||
           (i&&w.descendants[i-1].id>=c.id))return false;
        const bool protected_target=founder_policy::protected_citizen(c,w.tick,true)||
            founder_policy::contains(sanctuary,c.x,c.y);
        if(!protected_target&&draw(w.seed,p.year,c.id)>=winning_faces&&
           (!development::p::valid(c.birth_personality)||!development::p::valid(c.personality)||
            c.personality_sequence==UINT64_MAX||c.personality_tick>=w.tick))return false;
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
        }else if(!protected_target){
            // Direct survivors alone have actual exposure. Preserve immutable
            // inherited traits; this uses the shared event-keyed D100 law.
            const development::Exposure exposure{c.id,personality_tag|p.year,w.tick,
                c.personality_sequence+1,development::Experience::disaster_survival,
                survivor_significance,true,development::Impact::civilization_shattering};
            row.experience=development::resolve(development::project(c),exposure,
                development::event_roll(w.seed,c.id,exposure.event_id));
            if(!row.experience.valid)return false;
        }
    }
    if(fatal&&!hazard_death::finalize_late(w,proof))return false;
    // Both stable lists are sorted. Walk them once after mortality compacts
    // slots; never retain pointers into the pre-mortality array.
    std::size_t slot=0;
    for(std::size_t i=0;i<batch.size;++i){
        const auto& receipt=batch.rows[i].experience;
        if(!receipt.valid)continue;
        while(slot<w.descendant_count&&w.descendants[slot].id<receipt.source.pixel_id)++slot;
        if(slot==w.descendant_count||w.descendants[slot].id!=receipt.source.pixel_id)return false;
        auto& c=w.descendants[slot];
        c.personality=receipt.after;
        c.personality_sequence=receipt.source.sequence;
        c.personality_tick=w.tick;
    }
    return true;
}
}
