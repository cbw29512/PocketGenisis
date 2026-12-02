#pragma once
#include "world.hpp"

namespace genesis::profile {
// Read-only projection shared by device inspection and future public exports.
// An absent capability is not a zero score. Stable field order follows Capability.
struct Attribute {
    bool available{};
    unsigned birth{}, effective{};
};
using Attributes=std::array<Attribute,static_cast<unsigned>(Capability::count)>;

inline constexpr const char* attribute_names[]={
    "Endurance","Perception","Constitution","Strength","Intelligence"
};
inline Attributes attributes(const Citizen& c,std::uint64_t tick) noexcept {
    Attributes result{};
    // Immortal founders have no mortal attribute profile.
    if(c.id==1||c.id==2)return result;
    [[maybe_unused]] const auto set=[&](Capability kind,unsigned birth) noexcept {
        result[static_cast<unsigned>(kind)]={true,birth,effective_score(c,birth,tick,kind)};
    };
#ifdef PG_INHERITED_ENDURANCE_PROBE
    set(Capability::endurance,c.endurance);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
    set(Capability::perception,c.perception);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
    set(Capability::constitution,c.constitution);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
    set(Capability::strength,c.strength);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    set(Capability::intelligence,c.intelligence);
#endif
    return result;
}
}
