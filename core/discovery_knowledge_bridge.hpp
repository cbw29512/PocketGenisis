#pragma once
#include "discovery.hpp"
#include "technology_knowledge.hpp"

namespace genesis::discovery {
// These numeric IDs are a candidate registry, not the legacy profile ordinals.
// Never renumber or reuse an admitted ID. Disabled profiles retain their IDs.
enum class StableTech : knowledge::Id {
    fire=1,stone_tools=2,shelter=3,cooking=4,food_storage=5,
    farming=6,irrigation=7,husbandry=8,soil_amendment=9,heat_drying=10
};
inline constexpr std::array<StableTech,tech_count> stable_ids{{
    StableTech::fire,StableTech::stone_tools,StableTech::shelter,
    StableTech::cooking,StableTech::food_storage
#ifdef PG_AGRICULTURE_PROBE
    ,StableTech::farming
#endif
#ifdef PG_IRRIGATION_PROBE
    ,StableTech::irrigation
#endif
#ifdef PG_LIVESTOCK_PROBE
    ,StableTech::husbandry
#endif
#ifdef PG_MANURE_PROBE
    ,StableTech::soil_amendment
#endif
#ifdef PG_FOOD_DRYING_PROBE
    ,StableTech::heat_drying
#endif
}};
inline constexpr knowledge::Id stable_id(Tech tech) noexcept {
    const auto index=static_cast<std::size_t>(tech);
    return index<stable_ids.size()?static_cast<knowledge::Id>(stable_ids[index]):0;
}
inline constexpr Mask legacy_mask_all=static_cast<Mask>((1u<<tech_count)-1u);

// Only convert a mask from the SAME source profile. Legacy formats do not
// encode arbitrary cross-profile ordinals; a future migration must verify
// the source schema and rules before calling this adapter.
template<std::size_t Capacity>
bool import_legacy(Mask mask,knowledge::Book<Capacity>& out) noexcept {
    if(mask & ~legacy_mask_all) return false;
    knowledge::Book<Capacity> candidate;
    for(unsigned i=0;i<tech_count;++i)
        if((mask & tech_bit(static_cast<Tech>(i))) &&
           candidate.insert(stable_id(static_cast<Tech>(i)))!=knowledge::Insert::added)
            return false;
    out=candidate;
    return true;
}
template<std::size_t Capacity>
bool export_legacy(const knowledge::Book<Capacity>& book,Mask& out) noexcept {
    Mask candidate{};
    for(auto id:book) {
        bool found=false;
        for(unsigned i=0;i<tech_count;++i) {
            const auto tech=static_cast<Tech>(i);
            if(stable_id(tech)==id) {
                candidate|=tech_bit(tech);
                found=true;
                break;
            }
        }
        if(!found) return false;
    }
    out=candidate;
    return true;
}
} // namespace genesis::discovery
