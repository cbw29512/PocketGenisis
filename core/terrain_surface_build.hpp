#pragma once
#include "terrain_surface.hpp"

namespace genesis::terrain_surface {
inline bool generate(State& out,const terrain_probe::State& terrain,
                     const hydrology::State& drainage,std::uint8_t sea_level) noexcept {
    if(!terrain_probe::valid(terrain)||!hydrology::valid(drainage,terrain))return false;
    out.cells.fill(Cell{});
    out.sea_level=sea_level;out.rules=rules_id;
    std::array<std::uint16_t,tile_count> queue{};
    std::size_t head=0,tail=0;
    const auto enqueue_ocean=[&](std::size_t tile) noexcept {
        if(terrain.cells[tile].elevation>sea_level||
           out.cells[tile].kind==Kind::ocean)return;
        out.cells[tile].kind=Kind::ocean;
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
        auto& cell=out.cells[i];
        if(cell.kind==Kind::ocean)continue;
        if(hydrology::lake(drainage.cells[i]))cell.kind=Kind::lake;
        else if(hydrology::wet(drainage.cells[i]))cell.kind=Kind::river;
    }
    std::array<std::uint8_t,tile_count> visited{};
    head=tail=0;
    std::uint16_t body=0;
    for(std::size_t i=0;i<tile_count;++i) {
        if(!water(out.cells[i].kind)||visited[i])continue;
        if(body==tile_count)return false;
        ++body;head=tail=0;queue[tail++]=static_cast<std::uint16_t>(i);
        visited[i]=1;
        while(head<tail) {
            const auto tile=queue[head++];
            out.cells[tile].water_body_id=body;
            hydrology::neighbors(tile,[&](std::size_t next){
                if(water(out.cells[next].kind)&&!visited[next]) {
                    visited[next]=1;
                    queue[tail++]=static_cast<std::uint16_t>(next);
                }
            });
        }
    }
    // Validation is an explicit caller step; do not nest its 18 KiB scratch
    // arrays on top of generation's bounded queue/visited buffers.
    return true;
}

inline bool generate_seeded(State& out,const terrain_probe::State& terrain,
                            const hydrology::State& drainage,std::uint64_t seed) noexcept {
    return generate(out,terrain,drainage,sea_level_for_seed(seed));
}

inline bool valid(const State& state,const terrain_probe::State& terrain,
                  const hydrology::State& drainage) noexcept {
    if(state.rules!=rules_id||!terrain_probe::valid(terrain)||
       !hydrology::valid(drainage,terrain))return false;
    std::array<std::uint8_t,tile_count> visited{};
    std::array<std::uint16_t,tile_count> queue{};
    std::size_t head=0,tail=0;
    const auto enqueue_ocean=[&](std::size_t tile) noexcept {
        if(terrain.cells[tile].elevation>state.sea_level||visited[tile])return;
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
        const auto expected=visited[i]?Kind::ocean:
            hydrology::lake(drainage.cells[i])?Kind::lake:
            hydrology::wet(drainage.cells[i])?Kind::river:Kind::land;
        if(state.cells[i].kind!=expected||
           (water(expected)?!state.cells[i].water_body_id:
                            state.cells[i].water_body_id!=no_water_body))return false;
    }
    visited.fill(0);
    std::uint16_t body=0;
    for(std::size_t i=0;i<tile_count;++i) {
        if(!water(state.cells[i].kind)||visited[i])continue;
        ++body;
        if(state.cells[i].water_body_id!=body)return false;
        head=tail=0;queue[tail++]=static_cast<std::uint16_t>(i);visited[i]=1;
        while(head<tail) {
            const auto tile=queue[head++];
            bool mismatch=false;
            hydrology::neighbors(tile,[&](std::size_t next){
                if(!water(state.cells[next].kind))return;
                if(state.cells[next].water_body_id!=body){mismatch=true;return;}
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
