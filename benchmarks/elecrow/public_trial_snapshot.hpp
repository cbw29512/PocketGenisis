#pragma once
#include "../../core/pixel_profile.hpp"
#include "../../tools/lab_pixel_identity.hpp"
#include "../../core/discovery.hpp"
#include <ostream>

namespace genesis::observer::public_trial {
// Bounded RAM-trial diagnostic, not a persistent archive or official world.
// Refuse oversized frames instead of silently losing people or stalling USB
// indefinitely. Future gateway must use an incremental transport at scale.
inline constexpr std::size_t record_limit=128;
inline void row(std::ostream& out,const Citizen& c,std::uint64_t observed,
                unsigned cause,const lab::identity::Registry& names){
    const auto& name=names.get(c.id);
    // Registry names are generated ASCII letters plus the fixed Jr. suffix.
    out<<"PIXEL_V1,"<<c.id<<','<<name.given<<(name.namesake?" Jr.":"")
       <<','<<c.birth_tick<<','<<observed<<','<<cause<<','<<c.parent1<<','<<c.parent2
       <<','<<unsigned(c.purpose)<<','<<unsigned(c.action)<<','<<unsigned(c.health)
       <<','<<unsigned(c.hunger)<<','<<unsigned(c.thirst)<<','<<unsigned(c.fatigue);
    for(const auto& a:profile::attributes(c,observed)){
        if(a.available)out<<','<<a.birth<<','<<a.effective;
        else out<<",,";
    }
    out<<'\n';
}
inline void snapshot(std::ostream& out,const World& w,const discovery::State& research,
                     const lab::identity::Registry& names){
    const auto living=w.founders.size()+w.descendant_count;
    if(w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       living+w.archive_count>record_limit){
        out<<"PIXEL_FRAME_UNAVAILABLE_V1,"<<w.tick<<",capacity\n";return;
    }
    unsigned discoveries=0;
    for(const auto& r:research.first)discoveries+=r.founder!=0;
    out<<"PIXEL_FRAME_V1,"<<w.tick<<','<<w.seed<<','<<ticks_per_year
       <<','<<living<<','<<w.archive_count<<','<<discoveries<<'\n';
    for(const auto& c:w.founders)row(out,c,w.tick,0,names);
    for(std::size_t i=0;i<w.descendant_count;++i)row(out,w.descendants[i],w.tick,0,names);
    for(std::size_t i=0;i<w.archive_count;++i){
        const auto& d=w.archive[i];row(out,d.citizen,d.death_tick,unsigned(d.cause),names);
    }
    for(unsigned i=0;i<discovery::tech_count;++i){
        const auto& d=research.first[i];
        if(d.founder)out<<"PIXEL_DISCOVERY_V1,"<<i<<','<<d.founder<<','<<d.tick
                        <<','<<discovery::rules[i].name<<'\n';
    }
    out<<"PIXEL_FRAME_END_V1,"<<w.tick<<'\n';
}
}
