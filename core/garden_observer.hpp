#pragma once
#include "founder_policy.hpp"
#include "discovery.hpp"

namespace genesis::garden {
struct View {
    bool available{};
    std::size_t founders{},mortals{};
    discovery::Mask archived{};
    std::size_t total() const noexcept {return founders+mortals;}
};
// Explicit footprint supplied by caller; no hidden production size default.
inline founder_policy::Sanctuary upper_left(std::uint16_t columns,
                                           std::uint16_t rows) noexcept {
    return {0,0,columns,rows,founder_policy::Phase::founding};
}
// Read-only projection: count actual occupants, not historical births.
// Archive is supplied by the authoritative knowledge owner, never inferred
// from global discoveries or the obsolete founder research scheduler.
inline View inspect(const World& w,const founder_policy::Sanctuary& s,
                    std::uint16_t x,std::uint16_t y,
                    discovery::Mask archived) noexcept {
    if(!founder_policy::contains(s,x,y)||
       w.descendant_count>w.descendants.size()) return {};
    View v{};v.available=true;v.archived=archived;
    for(const auto& f:w.founders)
        if(founder_policy::is_founder(f.id)&&
           founder_policy::contains(s,f.x,f.y)) ++v.founders;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(founder_policy::is_mortal(c.id)&&c.health&&
           founder_policy::contains(s,c.x,c.y)) ++v.mortals;
    }
    return v;
}
}
