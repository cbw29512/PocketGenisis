#pragma once
#include "land_movement.hpp"
#include "resource_target.hpp"
#ifndef PG_PHYSICAL_SURFACE_PROBE
#error "Reachable resource search requires physical surface scratch state"
#endif

namespace genesis {
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
#if defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Sanctuary resource correction requires host qualification"
#endif
inline constexpr unsigned sanctuary_resource_rules_version=1;
#endif
// Search a bounded land component by actual walk distance, not geometric
// proximity. Reuse World scratch, with no allocation or saved route state.
// The availability callback is a read-only stock query and must not reenter
// pathfinding. Tie-break by tile index within the same path distance.
template<class Available>
inline ResourceTarget find_reachable_resource(const World& w,int x,int y,
        const Available& available,int max_steps) noexcept {
    if(max_steps<=0||!land_walkable(w,x,y))return {};
    auto& queue=w.surface_queue;
    auto& visited=w.surface_visited;
    const auto start=static_cast<std::uint16_t>(y*width+x);
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    std::size_t first=0,last=1,tail=1;
    queue[0]=start;visited[start]=1;
    ResourceTarget result{};
    for(int depth=0;first<last&&depth<=max_steps;++depth) {
        // Inspect the whole layer to preserve deterministic row-major ties.
        std::size_t best=w.tiles.size();
        if(depth)for(std::size_t i=first;i<last;++i) {
            const auto tile=queue[i];
            if(tile<best&&available(tile,w.tiles[tile]))best=tile;
        }
        if(best<w.tiles.size()) {
            result={int(best%width),int(best/width),true};break;
        }
        if(depth==max_steps)break;
        for(std::size_t i=first;i<last;++i) {
            const int cx=queue[i]%width,cy=queue[i]/width;
            for(unsigned d=0;d<4;++d) {
                const int nx=cx+dx[d],ny=cy+dy[d];
                if(!land_walkable(w,nx,ny))continue;
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
                // Availability must use exactly the same directed edge as
                // movement. Outside citizens cannot enter or cross Eden.
                if(!sanctuary_step_allowed(w,cx,cy,nx,ny))continue;
#endif
                const auto next=static_cast<std::uint16_t>(ny*width+nx);
                if(visited[next])continue;
                visited[next]=1;queue[tail++]=next;
            }
        }
        first=last;last=tail;
    }
    for(std::size_t i=0;i<tail;++i)visited[queue[i]]=0;
    return result;
}
}
