#pragma once
#include "world.hpp"
#include <array>
#include <cstdint>

namespace genesis::cordage {
// Abstract binding stock from finite rooted plant biomass. A local stock
// is bounded by physical tile identity and the existing unit width.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned slots=unsigned(width)*height;
#else
inline constexpr unsigned slots=64;
#endif
inline constexpr unsigned version=2;
static_assert(slots<=UINT16_MAX);
struct Lot {std::uint16_t tile{},units{};};
struct Store {
    std::array<Lot,slots> lots{};
    std::uint16_t count{};
    std::uint64_t produced{},consumed{};
};
inline constexpr std::size_t wire_size=slots*4+2+16;
inline bool valid(const Store& s) noexcept {
    if(s.count>slots)return false;
    std::uint64_t sum=0;
    for(unsigned i=0;i<slots;++i){
        const auto& l=s.lots[i];
        if(i<s.count){
            if(!l.units||l.tile>=std::size_t(width)*height||
               (i&&s.lots[i-1].tile>=l.tile))return false;
            sum+=l.units;
        }else if(l.tile||l.units)return false;
    }
    return s.consumed<=s.produced&&sum==s.produced-s.consumed;
}
struct Plan {unsigned slot{};bool existing{},ready{};};
inline Plan plan(const Store& s,unsigned tile,unsigned biomass) noexcept {
    if(!biomass||tile>=std::size_t(width)*height||s.count>slots||
       s.produced==UINT64_MAX)return {};
    unsigned i=0,last=s.count;
    while(i<last){
        const auto mid=i+(last-i)/2;
        if(s.lots[mid].tile<tile)i=mid+1;
        else last=mid;
    }
    const bool existing=i<s.count&&s.lots[i].tile==tile;
    if(existing?s.lots[i].units==UINT16_MAX:s.count==slots)return {};
    return {i,existing,true};
}
// One actual abstract biomass unit converted during one admitted work
// action. No free stock, automatic production or material from a flag.
inline bool make(Store& s,unsigned tile,std::uint16_t& biomass) noexcept {
    if(!valid(s))return false;
    const auto p=plan(s,tile,biomass);
    if(!p.ready)return false;
    if(!p.existing){
        for(unsigned i=s.count;i>p.slot;--i)s.lots[i]=s.lots[i-1];
        s.lots[p.slot]={static_cast<std::uint16_t>(tile),0};++s.count;
    }
    --biomass;++s.lots[p.slot].units;++s.produced;return true;
}
}
