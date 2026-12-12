#pragma once
#include "raw_hide_store.hpp"
#include "spatial_lookup.hpp"
#include "career_policy.hpp"
#include "founder_policy.hpp"

namespace genesis::material_demand {
// One neighborhood reserve of potential assembly inputs per living mortal.
// The center plus cardinal neighbors share available physical stock,
// so stepping one tile cannot manufacture another independent demand.
// This deliberately is a provisional stock target, not a new career, an
// automatic garment, or a claim that everyone immediately needs clothing.
// Actual consumption and migration reopen opportunities; surplus stays put.
inline constexpr unsigned version=1;
inline constexpr int radius=1;
struct Signal {
    unsigned required{},supplied{};
    unsigned pressure() const noexcept {return career::shortage_bps(required,supplied);}
};
// Reuse the compact spatial-count owner. A lazily built immutable
// reservation-phase snapshot is replaced with live post-mortality counts
// before committing the physical conversions.
struct Index {
    detail::TileCounts residents{};
    bool ready{};
    void build(const World& w,const founder_policy::Sanctuary* sanctuary) noexcept {
        if(ready)return;
        ready=true;
        if(w.descendant_count>descendant_capacity)return;
        for(unsigned i=0;i<w.descendant_count;++i){
            const auto& c=w.descendants[i];
            if(c.id>=3&&c.health&&c.birth_tick<=w.tick&&c.x<width&&c.y<height&&
               (!sanctuary||!founder_policy::contains(*sanctuary,c.x,c.y)))
                residents.add(c);
        }
        residents.sort();
    }
    unsigned target(const Citizen& worker,unsigned tile) const noexcept {
        if(tile>=unsigned(width)*height)return 0;
        Citizen probe=worker;probe.x=tile%width;probe.y=tile/width;
        // A qualified worker traveling toward real raw stock counts as one
        // arriving consumer, not a remote population or inventory debit.
        const auto n=residents.nearby(probe,radius);
        const auto distance=std::abs(int(worker.x)-int(probe.x))+std::abs(int(worker.y)-int(probe.y));
        return distance<=radius?std::max(1u,n):n+1;
    }
};
template<class Lots>
inline unsigned neighborhood_units(const Lots& lots,unsigned count,unsigned tile) noexcept {
    if(tile>=unsigned(width)*height||count>lots.size())return 0;
    Citizen at{};at.x=tile%width;at.y=tile/width;
    unsigned total=0;
    detail::local_rows(at,radius,[&](std::uint16_t first,std::uint16_t last) noexcept {
        const auto end=lots.begin()+count;
        auto entry=std::lower_bound(lots.begin(),end,first,
            [](const auto& lot,unsigned key) noexcept {return lot.tile<key;});
        for(;entry!=end&&entry->tile<=last;++entry)total+=entry->units;
    });
    return total;
}
inline Signal hides_at(const hides::Store& s,const Index& index,const Citizen& c,unsigned tile) noexcept {
    return {index.target(c,tile),neighborhood_units(s.prepared,s.prepared_count,tile)};
}
inline Signal cordage_at(const hides::Store& s,const Index& index,const Citizen& c,unsigned tile) noexcept {
    return {index.target(c,tile),neighborhood_units(s.bindings.lots,s.bindings.count,tile)};
}
}
