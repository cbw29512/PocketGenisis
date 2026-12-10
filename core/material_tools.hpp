#pragma once
#include "construction_tools.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "live_population_lookup.hpp"
#endif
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
    std::uint32_t active_custodies{};
#endif
    std::uint64_t crafted{},used{},repairs{},restored{};
};
inline constexpr std::size_t wire_size=slots+32
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +slots*8+4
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(b.active_custodies>slots)return false;
    unsigned custodians=0;
#endif
    for(unsigned i=0;i<slots;++i){
        const auto n=b.remaining[i];
        if(n>durability)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(b.custodian[i]&&(b.custodian[i]<3||!n))return false;
        custodians+=b.custodian[i]!=0;
#endif
        total+=n;
    }
    return total==b.crafted*durability+b.restored-b.used
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&custodians==b.active_custodies
#endif
        ;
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
    // Reject unavailable sites/stone in constant time; only a feasible
    // fabrication pays for the full conservation check before any debit.
    return tile<slots&&stone&&!b.remaining[tile]&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        b.crafted<UINT64_MAX/construction::tools::durability&&
        b.restored<=UINT64_MAX-(b.crafted+1)*construction::tools::durability&&
        valid(b)&&construction::tools::craft(b.remaining[tile],b.crafted,stone);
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
    // Only actual repaired inventory may add replacement durability.
    if(!can_repair(b,tile,stone)||!valid(b))return false;
    b.restored+=construction::tools::durability-b.remaining[tile];
    ++b.repairs;--stone;b.remaining[tile]=construction::tools::durability;return true;
}
inline bool use(Book& b,unsigned tile) noexcept {
    // Callers normally validate the enclosing material store, but this
    // shared public primitive must not debit a fabricated tool when used
    // independently. Cheap failure checks precede the full ledger scan.
    return tile<slots&&b.remaining[tile]&&
        b.remaining[tile]<=construction::tools::durability&&
        b.used!=UINT64_MAX&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        !b.custodian[tile]&&
#endif
        valid(b)&&construction::tools::use(b.remaining[tile],b.used);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Exclusive physical checkout of an ALREADY crafted, locally stored stone
// implement. Checkout is custody, not production, movement, or army admission.
inline bool assign(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    if(tile>=slots||mortal<3||!b.remaining[tile]||b.custodian[tile]||
       b.active_custodies>=slots||
       b.remaining[tile]>construction::tools::durability||!valid(b))return false;
    // One mortal cannot lock multiple independent workshop inventories.
    // Skip this scan entirely when no tool is checked out.
    if(b.active_custodies)
        for(const auto owner:b.custodian)if(owner==mortal)return false;
    b.custodian[tile]=mortal;++b.active_custodies;
    return true;
}
inline bool release(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    if(tile>=slots||mortal<3||b.custodian[tile]!=mortal||
       !b.remaining[tile]||!b.active_custodies||!valid(b))return false;
    b.custodian[tile]=0;--b.active_custodies;return true;
}
// One real durability unit is worn by the named custodian. The existing
// global crafted + repaired - used conservation ledger remains authoritative.
inline bool use_assigned(Book& b,unsigned tile,std::uint64_t mortal) noexcept {
    // A live custodian ID is not proof that the stocked item was manufactured.
    // Refuse corrupt or fabricated ledgers before any irreversible wear debit.
    if(tile>=slots||mortal<3||b.custodian[tile]!=mortal||!b.remaining[tile]||
       b.remaining[tile]>construction::tools::durability||b.used==UINT64_MAX||
       !b.active_custodies||!valid(b))return false;
    if(!construction::tools::use(b.remaining[tile],b.used))return false;
    if(!b.remaining[tile]){b.custodian[tile]=0;--b.active_custodies;}
    return true;
}
// Release site-local tool locks when the custodian has actually died or been
// archived. No physical item moves or appears. The zero-owner common case is
// constant time; scanning is restricted to worlds with checked-out tools.
inline bool reconcile_custodians(Book& b,const World& w) noexcept {
    if(!b.active_custodies)return true;
    if(!valid(b))return false;
    for(unsigned tile=0;tile<slots;++tile){
        const auto id=b.custodian[tile];
        if(!id)continue;
        const auto* person=live_citizen(w,id);
        // Checkout is local custody, never a portable item. Movement off
        // the workshop tile also frees the physically retained implement.
        // A pre-enlistment candidate has only *staged* custody; unless
        // the canonical service owner actually admitted them, release the
        // reservation instead of locking civilian tools indefinitely.
        if(person&&person->health&&
           person->military_service.status==military::service::Status::active&&
           person->x<width&&person->y<height&&
           unsigned(person->y)*width+person->x==tile)continue;
        b.custodian[tile]=0;--b.active_custodies;
    }
    return true;
}
#endif
}
