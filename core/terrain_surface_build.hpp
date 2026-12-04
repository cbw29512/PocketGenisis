#pragma once
#include "terrain_surface.hpp"

namespace genesis::terrain_surface {
struct ScratchReset {
    std::array<std::uint8_t,tile_count>& visited;
    ~ScratchReset(){visited.fill(0);}
};
inline bool generate(World& world,const terrain_probe::State& terrain,
                     const hydrology::State& drainage) noexcept {
    if(!terrain_probe::valid(terrain)||!hydrology::valid(drainage,terrain))return false;
    world.sea_level=sea_level_for_seed(world.seed);
    world.surface_rules=rules_id;
    for(auto& tile:world.tiles) {
        tile.surface=Surface::land;
        tile.water_body_id=no_water_body;
    }
    auto& queue=world.surface_queue;
    auto& visited=world.surface_visited;
    visited.fill(0);
    const ScratchReset reset{visited};
    std::size_t head=0,tail=0;
    const auto enqueue_ocean=[&](std::size_t tile) noexcept {
        if(terrain.cells[tile].elevation>world.sea_level||
           world.tiles[tile].surface==Surface::ocean)return;
        auto& ocean=world.tiles[tile];
        ocean.surface=Surface::ocean;
        // Tile.water is freshwater inventory, never the ocean itself.
        // Remove land resources from saltwater before any actor can access them.
        ocean.food=0;ocean.wood=0;ocean.water=0;ocean.stone=0;
        queue[tail++]=static_cast<std::uint16_t>(tile);
    };
    for(unsigned x=0;x<width;++x) {
        enqueue_ocean(x);
        enqueue_ocean((height-1)*width+x);
    }
    for(unsigned y=1;y+1<height;++y) {
        enqueue_ocean(std::size_t(y)*width);
        enqueue_ocean(std::size_t(y)*width+width-1);
    }
    while(head<tail) {
        const auto tile=queue[head++];
        hydrology::neighbors(tile,[&](std::size_t next){enqueue_ocean(next);});
    }
    for(std::size_t i=0;i<tile_count;++i) {
        auto& tile=world.tiles[i];
        if(tile.surface==Surface::ocean)continue;
        if(hydrology::lake(drainage.cells[i]))tile.surface=Surface::lake;
        else if(hydrology::wet(drainage.cells[i]))tile.surface=Surface::river;
    }
    visited.fill(0);
    head=tail=0;
    std::uint16_t body=0;
    for(std::size_t i=0;i<tile_count;++i) {
        if(!water(world.tiles[i].surface)||visited[i])continue;
        ++body;head=tail=0;queue[tail++]=static_cast<std::uint16_t>(i);
        visited[i]=1;
        while(head<tail) {
            const auto tile=queue[head++];
            world.tiles[tile].water_body_id=body;
            hydrology::neighbors(tile,[&](std::size_t next){
                if(water(world.tiles[next].surface)&&!visited[next]) {
                    visited[next]=1;
                    queue[tail++]=static_cast<std::uint16_t>(next);
                }
            });
        }
    }
    return true;
}

inline bool valid(const World& world,const terrain_probe::State& terrain,
                  const hydrology::State& drainage) noexcept {
    if(world.surface_rules!=rules_id||
       world.sea_level!=sea_level_for_seed(world.seed)||
       !terrain_probe::valid(terrain)||!hydrology::valid(drainage,terrain))return false;
    auto& visited=world.surface_visited;
    auto& queue=world.surface_queue;
    visited.fill(0);
    const ScratchReset reset{visited};
    std::size_t head=0,tail=0;
    const auto enqueue_ocean=[&](std::size_t tile) noexcept {
        if(terrain.cells[tile].elevation>world.sea_level||visited[tile])return;
        visited[tile]=1;queue[tail++]=static_cast<std::uint16_t>(tile);
    };
    for(unsigned x=0;x<width;++x) {
        enqueue_ocean(x);
        enqueue_ocean((height-1)*width+x);
    }
    for(unsigned y=1;y+1<height;++y) {
        enqueue_ocean(std::size_t(y)*width);
        enqueue_ocean(std::size_t(y)*width+width-1);
    }
    while(head<tail) {
        const auto tile=queue[head++];
        hydrology::neighbors(tile,[&](std::size_t next){enqueue_ocean(next);});
    }
    for(std::size_t i=0;i<tile_count;++i) {
        const auto expected=visited[i]?Surface::ocean:
            hydrology::lake(drainage.cells[i])?Surface::lake:
            hydrology::wet(drainage.cells[i])?Surface::river:Surface::land;
        const auto& tile=world.tiles[i];
        if(tile.surface!=expected||
           (water(expected)?!tile.water_body_id:tile.water_body_id!=no_water_body))return false;
        if(expected==Surface::ocean&&(tile.food||tile.wood||tile.water||tile.stone))return false;
    }
    visited.fill(0);
    std::uint16_t body=0;
    for(std::size_t i=0;i<tile_count;++i) {
        if(!water(world.tiles[i].surface)||visited[i])continue;
        ++body;
        if(world.tiles[i].water_body_id!=body)return false;
        head=tail=0;queue[tail++]=static_cast<std::uint16_t>(i);visited[i]=1;
        while(head<tail) {
            const auto tile=queue[head++];
            bool mismatch=false;
            hydrology::neighbors(tile,[&](std::size_t next){
                if(!water(world.tiles[next].surface))return;
                if(world.tiles[next].water_body_id!=body){mismatch=true;return;}
                if(!visited[next]) {
                    visited[next]=1;
                    queue[tail++]=static_cast<std::uint16_t>(next);
                }
            });
            if(mismatch)return false;
        }
    }
    return true;
}
}
