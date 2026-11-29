#pragma once
#include "world.hpp"
#include <array>

namespace genesis::scarcity {
// When local perception returns no resource, continue searching unknown
// terrain. Direction is stable for a short interval, independently seeded,
// and uses no information about distant resources or other RNG streams.
// One step per action; no supply or health is created.
struct Step {int x{},y{};bool found{};};
inline Step explore(const World& w,const Citizen& c) noexcept {
    constexpr std::uint64_t direction_period=16; // provisional lab parameter
    Rng rng{w.seed^0x5343415243495459ULL^c.id};
    Rng choice{rng.next()^(w.tick/direction_period)};
    std::uint32_t heading{};
    if(!choice.bounded(4,heading))return {};
    constexpr std::array<int,4> dx{{1,0,-1,0}},dy{{0,1,0,-1}};
    // At a map edge try other valid headings in a fixed order.
    for(unsigned offset=0;offset<4;++offset){
        const auto i=(heading+offset)%4;
        const int x=int(c.x)+dx[i],y=int(c.y)+dy[i];
        if(x>=0&&x<width&&y>=0&&y<height)return {x,y,true};
    }
    return {};
}
}
