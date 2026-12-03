#pragma once

#include "../../core/founder_recovery.hpp"
#ifdef PG_FATIGUE_PROBE
#include "../../core/fatigue.hpp"
#endif
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace genesis::observer {

// One display pixel represents one living Citizen. These are view-only
// categories derived from existing simulation state; they are not new needs,
// health fields, mechanics, probability checks or saved state.
enum class PixelStatus : std::uint8_t {
    healthy,
    hungry,
    dehydrated,
    sick,
    exhausted,
    recovering,
    critical
};

enum PixelCondition : std::uint8_t {
    condition_none       = 0,
    condition_hungry     = 1u << 0,
    condition_dehydrated = 1u << 1,
    condition_sick       = 1u << 2,
    condition_exhausted  = 1u << 3,
    condition_recovering = 1u << 4,
    condition_critical   = 1u << 5
};

inline constexpr std::uint16_t status_rgb565(unsigned r,unsigned g,unsigned b) noexcept {
    return static_cast<std::uint16_t>(((r&248u)<<8)|((g&252u)<<3)|(b>>3));
}

inline constexpr std::uint16_t pixel_status_color(PixelStatus status) noexcept {
    switch(status) {
        case PixelStatus::healthy:    return status_rgb565(52,220,98);   // green
        case PixelStatus::hungry:     return status_rgb565(255,148,35);  // orange
        case PixelStatus::dehydrated: return status_rgb565(45,165,255);  // blue
        case PixelStatus::sick:       return status_rgb565(255,220,40);  // yellow
        case PixelStatus::exhausted:  return status_rgb565(182,92,230);  // purple
        case PixelStatus::recovering: return status_rgb565(35,205,190);  // teal
        case PixelStatus::critical:   return status_rgb565(255,42,52);   // red
    }
    return status_rgb565(52,220,98);
}

inline constexpr const char* pixel_status_label(PixelStatus status) noexcept {
    switch(status) {
        case PixelStatus::healthy: return "Healthy";
        case PixelStatus::hungry: return "Hungry";
        case PixelStatus::dehydrated: return "Dehydrated";
        case PixelStatus::sick: return "Sick";
        case PixelStatus::exhausted: return "Exhausted";
        case PixelStatus::recovering: return "Recovering";
        case PixelStatus::critical: return "Critical";
    }
    return "Unknown";
}

inline bool pixel_has_illness(const Citizen& citizen) noexcept {
    for(const auto& disease:citizen.diseases)
        if(disease.illness)return true;
    return false;
}

// The flags retain every simultaneous condition for the inspection panel.
// A single map pixel uses primary_pixel_status() to show the top priority.
inline std::uint8_t pixel_conditions(const Citizen& citizen) noexcept {
    std::uint8_t flags=condition_none;
    const bool ill=pixel_has_illness(citizen);
    if(citizen.hunger>=12)flags|=condition_hungry;
    if(citizen.thirst>=12)flags|=condition_dehydrated;
    if(ill)flags|=condition_sick;
#ifdef PG_FATIGUE_PROBE
    if(citizen.fatigue>=fatigue::sleep_at)flags|=condition_exhausted;
#endif
    // Health 20 is the existing founder-incapacitation boundary. Applying
    // it to all living Pixels is a display-only warning, not a new rule.
    // At 100 hunger/thirst the existing mortality path starts health loss.
    if(citizen.health<=founder_incapacitation_health||
       citizen.hunger==100||citizen.thirst==100)
        flags|=condition_critical;
    // Match the existing natural-health-recovery eligibility exactly.
    if(citizen.health<100&&citizen.hunger<=24&&citizen.thirst<=24&&!ill)
        flags|=condition_recovering;
    return flags;
}

inline PixelStatus primary_pixel_status(const Citizen& citizen) noexcept {
    const auto flags=pixel_conditions(citizen);
    if(flags&condition_critical)return PixelStatus::critical;

    const bool hungry=(flags&condition_hungry)!=0;
    const bool dehydrated=(flags&condition_dehydrated)!=0;
    if(hungry&&dehydrated)
        return priority::water_first(citizen)?PixelStatus::dehydrated:PixelStatus::hungry;
    if(dehydrated)return PixelStatus::dehydrated;
    if(hungry)return PixelStatus::hungry;
    if(flags&condition_sick)return PixelStatus::sick;
    if(flags&condition_exhausted)return PixelStatus::exhausted;
    if(flags&condition_recovering)return PixelStatus::recovering;
    return PixelStatus::healthy;
}

inline void append_condition(char* output,std::size_t capacity,std::size_t& used,
                             const char* label) noexcept {
    if(!output||!capacity||used>=capacity-1)return;
    const int written=std::snprintf(output+used,capacity-used,"%s%s",used?"+":"",label);
    if(written<0)return;
    const auto remaining=capacity-used;
    used+=static_cast<std::size_t>(written)>=remaining?remaining-1:
          static_cast<std::size_t>(written);
}

// Two bounded lines keep all simultaneous conditions visible on the 300px
// inspection panel without allocating a String or changing simulation state.
inline void pixel_condition_lines(const Citizen& citizen,char* first,std::size_t first_capacity,
                                  char* second,std::size_t second_capacity) noexcept {
    if(!first||!first_capacity||!second||!second_capacity)return;
    first[0]='\0';second[0]='\0';
    std::size_t first_used=0,second_used=0;
    const auto flags=pixel_conditions(citizen);
    const auto append=[&](std::uint8_t flag,const char* label) noexcept {
        if(!(flags&flag))return;
        const auto extra=std::strlen(label)+(first_used?1u:0u);
        if(first_used+extra<=28)
            append_condition(first,first_capacity,first_used,label);
        else
            append_condition(second,second_capacity,second_used,label);
    };
    append(condition_critical,"critical");
    append(condition_dehydrated,"dehydrated");
    append(condition_hungry,"hungry");
    append(condition_sick,"sick");
    append(condition_exhausted,"exhausted");
    append(condition_recovering,"recovering");
    if(!first[0])std::snprintf(first,first_capacity,"healthy");
}

} // namespace genesis::observer
