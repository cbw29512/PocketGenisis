#pragma once
#include "technology_knowledge.hpp"

namespace genesis::discovery {
enum Tech : std::uint8_t { fire,stone_tools,shelter,cooking,food_storage,
#ifdef PG_AGRICULTURE_PROBE
    farming,
#endif
#ifdef PG_IRRIGATION_PROBE
    irrigation,
#endif
#ifdef PG_LIVESTOCK_PROBE
    husbandry,
#endif
#ifdef PG_MANURE_PROBE
    soil_amendment,
#endif
#ifdef PG_FOOD_DRYING_PROBE
    heat_drying,
#endif
    tech_count };
using Mask=std::uint16_t;
static_assert(tech_count<=16,"technology mask capacity");
inline constexpr Mask tech_bit(Tech t) noexcept {return unsigned(t)<unsigned(tech_count)?static_cast<Mask>(1u<<t):Mask{};}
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

// Centralize access to the legacy representation before storage migration.
// Unsupported identifiers never alias a different discovery.
inline constexpr Tech legacy_tech(knowledge::Id id) noexcept {
    for(unsigned i=0;i<tech_count;++i)
        if(stable_id(static_cast<Tech>(i))==id) return static_cast<Tech>(i);
    return tech_count;
}
inline constexpr bool knows(Mask mask,Tech tech) noexcept {
    return (mask&tech_bit(tech))!=0;
}
inline constexpr bool knows_id(Mask mask,knowledge::Id id) noexcept {
    return knows(mask,legacy_tech(id));
}
inline constexpr bool grant_id(Mask& mask,knowledge::Id id) noexcept {
    const auto flag=tech_bit(legacy_tech(id));
    if(!flag||(mask&flag)) return false;
    mask=static_cast<Mask>(mask|flag);
    return true;
}
} // namespace genesis::discovery
