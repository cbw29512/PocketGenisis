#pragma once
#include "world.hpp"
#include "founder_policy.hpp"
#include <array>
#include <algorithm>
#include <cstdlib>

namespace genesis::construction::local_demand {
// Match real residents to bounded local facility places. Each resident can
// occupy only one place, even when several catchments overlap. Augmenting
// paths reassign a previous resident when a later resident has fewer choices.
// Scratch depends on the physical catalog and place capacity, not population.
template<unsigned Sites,unsigned PerSite>
inline unsigned coverage(const World& w,const std::array<unsigned,Sites>& tiles,
        const std::array<bool,Sites>& enabled,unsigned radius,
        unsigned focus=unsigned(width)*height,unsigned* required=nullptr) noexcept {
    static_assert(Sites>0&&PerSite>0);
    constexpr unsigned places=Sites*PerSite;
    constexpr unsigned empty=unsigned(width)*height;
    std::array<unsigned,places> owner{};
    owner.fill(empty);
    unsigned capacity=0,matched=0;
    for(unsigned i=0;i<Sites;++i)if(enabled[i])capacity+=PerSite;
    if(required)*required=0;
    if(!capacity&&!required)return 0;
    const auto near=[&](unsigned a,unsigned b) noexcept {
        return unsigned(std::abs(int(a%width)-int(b%width))+
                        std::abs(int(a/width)-int(b/width)))<=radius;
    };
    // At most one visit per place per resident, including failed paths.
    const auto augment=[&](auto&& self,unsigned tile,std::array<bool,places>& seen) noexcept -> bool {
        for(unsigned i=0;i<Sites;++i){
            if(!enabled[i]||!near(tile,tiles[i]))continue;
            for(unsigned k=0;k<PerSite;++k){
                const auto p=i*PerSite+k;
                if(seen[p])continue;
                seen[p]=true;
                if(owner[p]==empty||self(self,owner[p],seen)){
                    owner[p]=tile;return true;
                }
            }
        }
        return false;
    };
    const auto add=[&](const Citizen& c) noexcept {
        if((matched==capacity&&!required)||!c.health||c.x>=width||c.y>=height)return;
        const auto tile=unsigned(c.y)*width+c.x;
        if(w.movement_sanctuary&&founder_policy::contains(*w.movement_sanctuary,c.x,c.y))return;
#ifdef PG_PHYSICAL_SURFACE_PROBE
        if(w.surface_rules&&(w.surface_rules!=physical_surface_rules_id||
           w.tiles[tile].surface!=Surface::land||w.tiles[tile].water_body_id))return;
#endif
        if(focus<empty&&!near(tile,focus))return;
        if(required)++*required;
        if(matched==capacity)return;
        std::array<bool,places> seen{};
        if(augment(augment,tile,seen))++matched;
    };
    for(const auto& c:w.founders)add(c);
    for(std::size_t i=0;i<w.descendant_count&&(required||matched<capacity);++i)add(w.descendants[i]);
    return matched;
}
}
