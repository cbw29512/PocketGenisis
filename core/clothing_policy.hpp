#pragma once
#include <cstdint>
namespace genesis::clothing {
// Production belongs to the maker; ownership belongs to the recipient.
inline constexpr unsigned version=3,cold_relief=30;
struct Book {std::uint64_t issued{},made{},received{};};
inline constexpr unsigned condition(const Book& b,std::uint64_t tick,std::uint64_t lifetime) noexcept {
    if(!b.issued||!lifetime||tick<b.issued||tick-b.issued>=lifetime)return 0;
    return unsigned(100-(tick-b.issued)*100/lifetime);
}
}
