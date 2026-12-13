#pragma once
#include "world.hpp"
#include <array>
namespace genesis::carrying {
inline constexpr unsigned version=1;
inline constexpr unsigned durability=8;
struct Assets {
    std::array<std::uint8_t,width*height> remaining{};
    std::uint64_t made{},trips{};
};
inline constexpr std::size_t wire_size=width*height+16;
inline bool valid(const Assets& a) noexcept {
    if(a.made>UINT64_MAX/durability||a.trips>a.made*durability)return false;
    std::uint64_t wear=0;
    for(auto n:a.remaining){if(n>durability)return false;wear+=n;}
    return wear==a.made*durability-a.trips;
}
}
