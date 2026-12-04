#pragma once
#include "world.hpp"
#include "resource_target.hpp"
#ifdef PG_PHYSICAL_SURFACE_PROBE
#include "freshwater_access.hpp"
#endif
#include <cstdlib>

namespace genesis {
// Reference Manhattan radius. 144 candidates; optional perception cap 220.
inline constexpr int search_radius=8;
#ifdef PG_INHERITED_PERCEPTION_PROBE
inline constexpr int maximum_search_radius=10;
#else
inline constexpr int maximum_search_radius=search_radius;
#endif
inline int awareness_radius(const Citizen& c,std::uint64_t tick=0) noexcept {
#ifdef PG_INHERITED_PERCEPTION_PROBE
    return capability::perception_radius(effective_score(c,c.perception,tick,Capability::perception));
#else
    (void)c;(void)tick;return search_radius;
#endif
}

inline bool resource_accessible([[maybe_unused]] const World& world,[[maybe_unused]] std::size_t tile) noexcept {
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(world.surface_rules)
        return world.surface_rules==physical_surface_rules_id&&
               world.tiles[tile].surface==Surface::land&&world.tiles[tile].water_body_id==0;
#endif
    return true;
}
inline bool drinkable_stock_available(const World& world,std::size_t tile) noexcept {
    if(tile>=world.tiles.size())return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(world.surface_rules) {
        if(world.surface_rules!=physical_surface_rules_id||
           world.tiles[tile].surface!=Surface::land||world.tiles[tile].water_body_id)
            return false;
        return world.tiles[tile].water>0||freshwater_access::available_from_shore(world,tile);
    }
#endif
    return world.tiles[tile].water>0;
}
} // namespace genesis
#ifdef PG_PHYSICAL_SURFACE_PROBE
#include "reachable_resource.hpp"
#endif
namespace genesis {
// Nearest reachable stock on physical maps; legacy profiles retain the existing ring search.
template<class Available>
inline ResourceTarget find_local_resource(const World& w,int x,int y,const Available& available,int radius=search_radius) noexcept {
    if(x<0 || x>=width || y<0 || y>=height) return {};
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules)return find_reachable_resource(w,x,y,available,
        radius<maximum_search_radius?radius:maximum_search_radius);
#endif
    // Nearest nonempty tile wins; stable row-major order breaks ties.
    // Searching successive rings also allows crossing a depleted local tile.
    for(int distance=1;distance<=radius&&distance<=maximum_search_radius;++distance) {
        for(int dy=-distance;dy<=distance;++dy) {
            const int dx=distance-std::abs(dy);
            const int yy=y+dy;
            if(yy<0 || yy>=height) continue;
            for(int side=0;side<(dx==0?1:2);++side) {
                const int xx=x+(side==0?-dx:dx);
                if(xx<0 || xx>=width) continue;
                const auto i=static_cast<std::size_t>(yy)*width+static_cast<std::size_t>(xx);
                if(resource_accessible(w,i)&&available(i,w.tiles[i])) return {xx,yy,true};
            }
        }
    }
    return {};
}
inline ResourceTarget find_resource(const World& w,int x,int y,bool water,int radius=search_radius) noexcept {
    return find_local_resource(w,x,y,[&w,water](std::size_t i,const Tile& t) noexcept {
        return water?drinkable_stock_available(w,i):t.food>0;
    },radius);
}
inline ResourceTarget find_resource(const World& w,const Citizen& c,bool water) noexcept {
    return find_resource(w,c.x,c.y,water,awareness_radius(c,w.tick));
}
// Only desperate founders use this bounded fallback after local search fails.
inline ResourceTarget find_distant_resource(const World& w,int x,int y,bool water) noexcept {
    if(x<0||x>=width||y<0||y>=height) return {};
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules)return find_reachable_resource(w,x,y,
        [&w,water](std::size_t i,const Tile& t) noexcept {
            return water?drinkable_stock_available(w,i):t.food>0;
        },12);
#endif
    ResourceTarget best{};
    int best_distance=width+height;
    for(int yy=0;yy<height;++yy) {
        for(int xx=0;xx<width;++xx) {
            const auto tile=static_cast<std::size_t>(yy)*width+static_cast<std::size_t>(xx);
            const auto& t=w.tiles[tile];
            const int distance=std::abs(xx-x)+std::abs(yy-y);
            if(resource_accessible(w,tile)&&(water?drinkable_stock_available(w,tile):t.food>0)&&distance<best_distance) {
                best={xx,yy,true};
                best_distance=distance;
            }
        }
    }
    return best;
}
} // namespace genesis
