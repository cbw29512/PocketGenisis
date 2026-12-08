#pragma once
#include "construction_tools.hpp"
#include <array>
namespace genesis::material_tools {
inline constexpr unsigned version=1;
inline constexpr unsigned slots=unsigned(width)*height;
// Local implements stay at actual workshop tiles. One byte per tile.
struct Book {
    std::array<std::uint8_t,slots> remaining{};
    std::uint64_t crafted{},used{};
};
inline constexpr std::size_t wire_size=slots+16;
inline bool valid(const Book& b) noexcept {
    constexpr auto durability=construction::tools::durability;
    if(b.crafted>UINT64_MAX/durability||b.used>b.crafted*durability)return false;
    std::uint64_t total=0;
    for(auto n:b.remaining){if(n>durability)return false;total+=n;}
    return total==b.crafted*durability-b.used;
}
inline bool available(const Book& b,unsigned tile,unsigned stone) noexcept {
    return tile<slots&&(b.remaining[tile]?
        b.remaining[tile]<=construction::tools::durability&&b.used!=UINT64_MAX:
        stone&&b.crafted<UINT64_MAX/construction::tools::durability);
}
inline bool craft(Book& b,unsigned tile,std::uint16_t& stone) noexcept {
    return tile<slots&&construction::tools::craft(b.remaining[tile],b.crafted,stone);
}
inline bool use(Book& b,unsigned tile) noexcept {
    return tile<slots&&construction::tools::use(b.remaining[tile],b.used);
}
}
