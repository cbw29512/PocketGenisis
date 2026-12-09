#pragma once
#include "wildlife_breeding.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "cordage_store.hpp"
#include "material_tools.hpp"
#endif
#include <array>
#include <cstdint>
#include <limits>

namespace genesis::hides {
// Abstract raw material units, not kilograms. No crafted leather or garment
// benefit is granted by this stock. The fixed table bounds memory.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Raw lots retain their individual expiration clocks. Prepared stocks
// occupy at most one record per physical tile, not one per civilization.
inline constexpr unsigned slots=static_cast<unsigned>(descendant_capacity);
inline constexpr unsigned prepared_slots=unsigned(width)*height;
#else
inline constexpr unsigned slots=64,prepared_slots=64;
#endif
static_assert(slots<=UINT16_MAX&&prepared_slots<=UINT16_MAX);
inline constexpr std::uint64_t lifetime=ticks_per_year*3/365;
inline constexpr std::array<unsigned,wildlife::species_count> yield{{2,1,2,3,0,0,0}};
struct Lot {
    std::uint64_t expires{};
    std::uint16_t tile{},units{};
};
// Processed stock is local and not yet wearable equipment.
struct PreparedLot {std::uint16_t tile{},units{};};
struct Store {
    std::array<Lot,slots> lots{};
    std::uint16_t count{};
    std::uint64_t produced{},spoiled{},discarded{};
    std::uint8_t fault{};
    std::array<PreparedLot,prepared_slots> prepared{};
    std::uint16_t prepared_count{};
    std::uint64_t converted{},water_used{},stone_used{},work_used{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    cordage::Store bindings{};
    std::uint64_t garments_made{};
    std::uint64_t protective_attempts{},protective_assemblies{},protective_hide{},protective_binding{};
    std::uint64_t protective_hide_scrap{},protective_binding_scrap{};
    material_tools::Book tools{};
#endif
};
inline constexpr std::size_t wire_size=slots*(8+2+2)+2+3*8+1+
    prepared_slots*(2+2)+2+4*8
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +cordage::wire_size+7*8+material_tools::wire_size
#endif
    ;
inline std::uint64_t balance(const Store& s) noexcept {
    std::uint64_t total=0;
    for(unsigned n=0;n<s.count&&n<slots;++n)total+=s.lots[n].units;
    return total;
}
inline bool valid(const Store& s,std::uint64_t tick) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!material_tools::valid(s.tools)||s.tools.used<s.garments_made||
       s.tools.used-s.garments_made!=s.protective_attempts||
       s.protective_assemblies>s.protective_attempts||
       !cordage::valid(s.bindings)||s.bindings.consumed<s.garments_made||
       s.protective_binding>s.bindings.consumed-s.garments_made||
       s.bindings.consumed-s.garments_made-s.protective_binding!=s.protective_binding_scrap||
       s.garments_made>s.converted||s.protective_hide>s.converted-s.garments_made||
       s.protective_hide_scrap>s.converted-s.garments_made-s.protective_hide||
       (s.protective_attempts==s.protective_assemblies&&
        (s.protective_hide_scrap||s.protective_binding_scrap))||
       s.protective_assemblies>s.protective_hide||
       s.protective_assemblies>s.protective_binding||
       (!s.protective_assemblies&&(s.protective_hide||s.protective_binding)))return false;
#endif
    if(s.fault||s.count>slots||s.spoiled>s.produced||
       s.discarded>s.produced-s.spoiled)return false;
    for(unsigned n=0;n<slots;++n){
        const auto& lot=s.lots[n];
        if(n<s.count){
            if(!lot.units||lot.units>3||lot.tile>=std::size_t(width)*height||
               lot.expires<=tick||lot.expires-tick>lifetime||
               (n&&lot.expires<s.lots[n-1].expires))return false;
        }else if(lot.units||lot.tile||lot.expires)return false;
    }
    if(s.converted>s.produced-s.spoiled-s.discarded||
       s.prepared_count>prepared_slots||s.water_used!=s.converted||
       s.stone_used!=s.converted||s.work_used!=s.converted)return false;
    std::uint64_t prepared_total=0;
    for(unsigned n=0;n<prepared_slots;++n){
        const auto& lot=s.prepared[n];
        if(n<s.prepared_count){
            if(!lot.units||lot.tile>=std::size_t(width)*height||
               (n&&lot.tile<=s.prepared[n-1].tile))return false;
            prepared_total+=lot.units;
        }else if(lot.tile||lot.units)return false;
    }
    return prepared_total==s.converted
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           -s.garments_made-s.protective_hide-s.protective_hide_scrap
#endif
           &&
           balance(s)==s.produced-s.spoiled-s.discarded-s.converted;
}
// Expire oldest lots first; the usual tick is one comparison, no map pass.
inline void expire(Store& s,std::uint64_t tick) noexcept {
    if(s.fault)return;
    // Reject corrupt bounds before indexing, and stage the expired prefix
    // before changing the cumulative ledger or moving any lots.
    if(s.count>slots||s.spoiled>s.produced||
       s.discarded>s.produced-s.spoiled||
       s.converted>s.produced-s.spoiled-s.discarded){
        s.fault=1;return;
    }
    const auto available=s.produced-s.spoiled-s.discarded-s.converted;
    unsigned n=0;
    std::uint64_t expired=0;
    while(n<s.count&&s.lots[n].expires<=tick){
        const auto units=s.lots[n].units;
        if(!units||units>3||units>available-expired){
            s.fault=1;return;
        }
        expired+=units;++n;
    }
    s.spoiled+=expired;
    if(!n)return;
    for(unsigned j=n;j<s.count;++j)s.lots[j-n]=s.lots[j];
    for(unsigned j=s.count-n;j<s.count;++j)s.lots[j]={};
    s.count-=n;
}
// Called only by an actual human animal-removal transaction. A full table
// discards the new byproduct; it never blocks a meal or erases an old lot.
inline void record(Store& s,std::size_t tile,wildlife::Species species,
                   std::uint64_t tick) noexcept {
    if(s.fault)return;
    if(species>=yield.size()||tile>=std::size_t(width)*height){
        s.fault=1;return;
    }
    const auto units=yield[species];
    if(!units)return;
    if(tick>std::numeric_limits<std::uint64_t>::max()-lifetime||
       s.produced>std::numeric_limits<std::uint64_t>::max()-units){
        s.fault=1;return;
    }
    expire(s,tick);
    if(s.fault)return;
    const auto deadline=tick+lifetime;
    // Reject an out-of-order source before crediting any new production.
    if(s.count&&s.lots[s.count-1].expires>deadline){s.fault=1;return;}
    s.produced+=units;
    if(s.count==slots){s.discarded+=units;return;}
    s.lots[s.count++]={deadline,static_cast<std::uint16_t>(tile),
                       static_cast<std::uint16_t>(units)};
}
// Reconcile stock provenance with authoritative animal-removal counters.
inline bool add_expected(std::uint64_t& total,std::uint64_t animals,
                         unsigned units) noexcept {
    if(units&&animals>(std::numeric_limits<std::uint64_t>::max()-total)/units)
        return false;
    total+=animals*units;return true;
}
}
