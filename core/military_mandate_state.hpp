#pragma once
#include "rng.hpp"
#include <cstdint>

namespace genesis::military::mandate {
// The last actual decision of an existing local government. No soldiers,
// equipment, territory or supplies are implied by an approved mandate.
inline constexpr unsigned version=1,faces=1000;
inline constexpr std::uint64_t domain=UINT64_C(0x4d494c4d414e4431);
struct Book {
    std::uint64_t organization{},chair{},term{},serial{},decided{},revoked{};
    unsigned fields{},winning_faces{},roll{};
};
inline bool valid(const Book& b,std::uint64_t tick,std::uint64_t formed,
                  unsigned field_mask) noexcept {
    if(!b.decided)return !b.organization&&!b.chair&&!b.term&&!b.serial&&!b.revoked&&
        !b.fields&&!b.winning_faces&&!b.roll;
    return b.organization&&b.chair>=3&&b.term>=b.organization&&b.serial&&
        b.serial<=formed&&b.decided>=b.term&&b.decided<=tick&&
        b.fields&&!(b.fields&~field_mask)&&b.winning_faces>0&&b.winning_faces<faces&&
        b.roll<faces&&(!b.revoked||(b.revoked>=b.decided&&b.revoked<=tick&&b.roll<b.winning_faces));
}
inline unsigned draw(std::uint64_t seed,std::uint64_t organization,
                     std::uint64_t chair,std::uint64_t term,
                     std::uint64_t serial) noexcept {
    Rng root{seed^domain};Rng polity{root.next()^organization};
    Rng leader{polity.next()^chair};Rng session{leader.next()^term};
    Rng rng{session.next()^serial};std::uint32_t raw{};rng.bounded(faces,raw);
    return raw;
}
inline bool replay(const Book& b,std::uint64_t seed) noexcept {
    return !b.decided||b.roll==draw(seed,b.organization,b.chair,b.term,b.serial);
}
inline bool approved(const Book& b) noexcept {
    return b.decided&&!b.revoked&&b.roll<b.winning_faces;
}
}
