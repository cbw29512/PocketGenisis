#pragma once
#include <cstdint>
namespace genesis::clothing {
// One garment is owned by its maker. Provisional insulation and lifetime.
inline constexpr unsigned version=1,cold_relief=30;
struct Book {std::uint64_t issued{},made{};};
inline constexpr unsigned condition(const Book& b,std::uint64_t tick,std::uint64_t lifetime) noexcept {
    if(!b.issued||!lifetime||tick<b.issued||tick-b.issued>=lifetime)return 0;
    return unsigned(100-(tick-b.issued)*100/lifetime);
}
}
