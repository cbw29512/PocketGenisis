#pragma once
#include <cstdint>
#include <algorithm>
#include "wildlife_breeding.hpp"
namespace genesis::wildlife::forage {
// First compact plant functional group. Human-edible harvest remains in
// Tile.food. Grazers and browsers use this separate rooted plant stock.
// Mixed diets and browse/grass separation are later extensions.
inline constexpr bool uses_forage(std::size_t k) noexcept {
    return k==deer||k==rabbit||k==cattle;
}
inline constexpr unsigned limit=100;
inline unsigned renew(std::uint16_t& stock,unsigned cap,unsigned amount) noexcept {
    const auto room=cap>stock?cap-stock:0u;
    const auto actual=std::min(room,amount);
    stock+=actual;return actual;
}
}
