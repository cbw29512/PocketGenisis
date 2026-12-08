#pragma once
#include "world.hpp"
#include <algorithm>
#include <cstdlib>
#include <limits>

namespace genesis::impact_stock {
// Shared physical stock-loss transaction; no mortality, crater, or
// new resource generation. Geometry and loss fraction are explicit inputs.
struct Footprint {
    std::size_t center{};
    unsigned radius{},loss_percent{};
};
struct Loss {
    std::uint64_t food{},wood{};
    unsigned tiles{};
};
inline bool valid(const World& w,const Footprint& f) noexcept {
    return f.center<w.tiles.size()&&f.radius<=unsigned(width)+height&&f.loss_percent<=100;
}
template<class Visit>
inline void each(const Footprint& f,const Visit& visit) noexcept {
    const int cx=int(f.center%width),cy=int(f.center/width),r=int(f.radius);
    for(int y=std::max(0,cy-r);y<=std::min(int(height)-1,cy+r);++y)
        for(int x=std::max(0,cx-r);x<=std::min(int(width)-1,cx+r);++x)
            if(std::abs(x-cx)+std::abs(y-cy)<=r)
                visit(std::size_t(y)*width+unsigned(x));
}
inline unsigned debit(unsigned stock,unsigned percent) noexcept {
    return unsigned(std::uint64_t(stock)*percent/100);
}
struct AllTiles {bool operator()(std::size_t) const noexcept {return true;}};
template<class Admit>
inline bool measure_filtered(const World& w,const Footprint& f,Loss& out,const Admit& admit) noexcept {
    out={};if(!valid(w,f))return false;
    each(f,[&](std::size_t i) noexcept {
        if(!admit(i))return;
        const auto& t=w.tiles[i];
        out.food+=debit(t.food,f.loss_percent);
        out.wood+=debit(t.wood,f.loss_percent);
        ++out.tiles;
    });
    return true;
}
// Preflight both counters before any mutation. The transaction owns
// only this footprint; caller owns event identity and once-only execution.
inline bool measure(const World& w,const Footprint& f,Loss& out) noexcept {
    return measure_filtered(w,f,out,AllTiles{});
}
template<class Admit>
inline bool apply_filtered(World& w,const Footprint& f,std::uint64_t& food_total,
                  std::uint64_t& wood_total,Loss& out,const Admit& admit) noexcept {
    Loss next{};
    if(!measure_filtered(w,f,next,admit)||food_total>std::numeric_limits<std::uint64_t>::max()-next.food||
       wood_total>std::numeric_limits<std::uint64_t>::max()-next.wood){
        out={};return false;
    }
    each(f,[&](std::size_t i) noexcept {
        if(!admit(i))return;
        auto& t=w.tiles[i];
        t.food-=debit(t.food,f.loss_percent);
        t.wood-=debit(t.wood,f.loss_percent);
    });
    food_total+=next.food;wood_total+=next.wood;out=next;return true;
}
inline bool apply(World& w,const Footprint& f,std::uint64_t& food_total,
                  std::uint64_t& wood_total,Loss& out) noexcept {
    return apply_filtered(w,f,food_total,wood_total,out,AllTiles{});
}
}
