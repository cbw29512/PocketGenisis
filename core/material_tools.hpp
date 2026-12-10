#pragma once
#include "construction_tools.hpp"
#include <array>
namespace genesis::material_tools {
inline constexpr unsigned version=3;
inline constexpr unsigned slots=unsigned(width)*height;
// Local implements stay at actual workshop tiles. One byte per tile.
struct Book {
    std::array<std::uint8_t,slots> remaining{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A local stone implement is assigned to at most one stable mortal ID.
    // Physical inventory stays at its workshop tile; it cannot travel or
    // count as a weapon/armor until a qualified separate equipment owner exists.
    std::array<std::uint64_t,slots> custodian{};
#endif
    std::uint64_t crafted{},used{},repairs{},restored{};
};
inline constexpr std::size_t wire_size=slots+32
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +slots*8
#endif
    ;
inline bool valid(const Book& b) noexcept {
    constexpr auto durability=construction::tools::durability;
    if(b.crafted>UINT64_MAX/durability||b.repairs>b.restored||
       b.restored>UINT64_MAX-b.crafted*durability||
       b.used>b.crafted*durability+b.restored)return false;
    if(bool(b.repairs)!=bool(b.restored)||
       (b.repairs&&((b.restored-1)/(durability-1)>=b.repairs)))return false;
    std::uint64_t total=0;
    for(unsigned i=0;i<slots;++i){
        const auto n=b.remaining[i];
        if(n>durability)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(b.custodian[i]&&(b.custodian[i]<3||!n))return false;
#endif
        total+=n;
    }
    return total==b.crafted*durability+b.restored-b.used;
}
inline bool available(const Book& b,unsigned tile,unsigned stone) noexcept {
    return tile<slots&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        (b.remaining[tile]?
        b.remaining[tile]<=construction::tools::durability&&b.used!=UINT64_MAX:
        stone&&b.crafted<UINT64_MAX/construction::tools::durability);
}
inline bool craft(Book& b,unsigned tile,std::uint16_t& stone) noexcept {
    return tile<slots&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        b.crafted<UINT64_MAX/construction::tools::durability&&
        b.restored<=UINT64_MAX-(b.crafted+1)*construction::tools::durability&&
        construction::tools::craft(b.remaining[tile],b.crafted,stone);
}
// A worn but still usable implement can be repaired using actual stone.
inline bool can_repair(const Book& b,unsigned tile,unsigned stone) noexcept {
    constexpr auto d=construction::tools::durability;
    return tile<slots&&stone&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        b.remaining[tile]>0&&b.remaining[tile]<d&&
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
    return tile<slots&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        construction::tools::use(b.remaining[tile],b.used);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Exclusive physical checkout of an ALREADY crafted, locally stored stone
// implement. Checkout is custody, not production, movement, or army admission.
inline bool assign(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    if(tile>=slots||mortal<3||!b.remaining[tile]||b.custodian[tile]||
       b.remaining[tile]>construction::tools::durability||!valid(b))return false;
    b.custodian[tile]=mortal;
    return true;
}
inline bool release(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    if(tile>=slots||mortal<3||b.custodian[tile]!=mortal||
       !b.remaining[tile])return false;
    b.custodian[tile]=0;return true;
}
// One real durability unit is worn by the named custodian. The existing
// global crafted + repaired - used conservation ledger remains authoritative.
inline bool use_assigned(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    if(tile>=slots||mortal<3||b.custodian[tile]!=mortal||!b.remaining[tile]||
       b.remaining[tile]>construction::tools::durability||b.used==UINT64_MAX)return false;
    if(!construction::tools::use(b.remaining[tile],b.used))return false;
    if(!b.remaining[tile])b.custodian[tile]=0;
    return true;
}
#endif
}
