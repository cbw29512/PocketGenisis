#pragma once
#include "construction_tools.hpp"
#include <array>
namespace genesis::material_tools {
inline constexpr unsigned version=2;
inline constexpr unsigned slots=unsigned(width)*height;
// Local implements stay at actual workshop tiles. One byte per tile.
struct Book {
    std::array<std::uint8_t,slots> remaining{};
    std::uint64_t crafted{},used{},repairs{},restored{};
};
inline constexpr std::size_t wire_size=slots+32;
inline bool valid(const Book& b) noexcept {
    constexpr auto durability=construction::tools::durability;
    if(b.crafted>UINT64_MAX/durability||b.repairs>b.restored||
       b.restored>UINT64_MAX-b.crafted*durability||
       b.used>b.crafted*durability+b.restored)return false;
    if(bool(b.repairs)!=bool(b.restored)||
       (b.repairs&&((b.restored-1)/(durability-1)>=b.repairs)))return false;
    std::uint64_t total=0;
    for(auto n:b.remaining){if(n>durability)return false;total+=n;}
    return total==b.crafted*durability+b.restored-b.used;
}
inline bool available(const Book& b,unsigned tile,unsigned stone) noexcept {
    return tile<slots&&(b.remaining[tile]?
        b.remaining[tile]<=construction::tools::durability&&b.used!=UINT64_MAX:
        stone&&b.crafted<UINT64_MAX/construction::tools::durability);
}
inline bool craft(Book& b,unsigned tile,std::uint16_t& stone) noexcept {
    return tile<slots&&b.crafted<UINT64_MAX/construction::tools::durability&&
        b.restored<=UINT64_MAX-(b.crafted+1)*construction::tools::durability&&
        construction::tools::craft(b.remaining[tile],b.crafted,stone);
}
// A worn but still usable implement can be repaired using actual stone.
inline bool can_repair(const Book& b,unsigned tile,unsigned stone) noexcept {
    constexpr auto d=construction::tools::durability;
    return tile<slots&&stone&&b.remaining[tile]>0&&b.remaining[tile]<d&&
        b.repairs!=UINT64_MAX&&b.crafted<=UINT64_MAX/d&&
        b.restored<=UINT64_MAX-b.crafted*d&&
        d-b.remaining[tile]<=UINT64_MAX-b.crafted*d-b.restored;
}
inline bool repair(Book& b,unsigned tile,std::uint16_t& stone) noexcept {
    if(!can_repair(b,tile,stone))return false;
    b.restored+=construction::tools::durability-b.remaining[tile];
    ++b.repairs;--stone;b.remaining[tile]=construction::tools::durability;return true;
}
inline bool use(Book& b,unsigned tile) noexcept {
    return tile<slots&&construction::tools::use(b.remaining[tile],b.used);
}
}
