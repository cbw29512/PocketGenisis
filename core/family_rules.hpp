#pragma once
#include <cstdint>

namespace genesis::family_rules {
// Versioned host experiment. All thresholds are integer parameters.
// No new probability draws are introduced by a rejected opportunity.
#ifdef PG_LAB_HIGHER_FERTILITY_EXPERIMENT
// Separate biology/checkpoint identity; never resume a lower-rate world here.
inline constexpr std::uint16_t version=2;
inline constexpr unsigned baseline_faces=350; // provisional matched-seed treatment
#else
inline constexpr std::uint16_t version=1;
inline constexpr unsigned baseline_faces=250;
#endif
inline constexpr unsigned opportunity_pulses=12; // 1/6 of a simulated year
inline constexpr int resource_radius=8,meeting_radius=2,search_radius=8;
inline constexpr unsigned minimum_health=50,maximum_need=24;
inline constexpr unsigned maximum_fatigue=71,minimum_stock=12;
inline constexpr unsigned minimum_carried=1;
inline constexpr unsigned minimum_drive_chance=5,drive_chance_span=40;
inline constexpr unsigned dice_faces=1000;
inline constexpr std::uint64_t identity_parameters[]={
    version,opportunity_pulses,resource_radius,meeting_radius,search_radius,
    minimum_health,maximum_need,maximum_fatigue,minimum_stock,minimum_carried,
    minimum_drive_chance,drive_chance_span,dice_faces
#ifdef PG_LAB_HIGHER_FERTILITY_EXPERIMENT
    ,baseline_faces
#endif
};
static_assert(baseline_faces>0&&baseline_faces<dice_faces);
static_assert(dice_faces==1000,"Conception uses a D1000 and basis-point fertility");
static_assert(opportunity_pulses>0&&meeting_radius>0&&search_radius>=meeting_radius&&resource_radius>0);
static_assert(minimum_drive_chance+drive_chance_span<=100&&minimum_health<=100&&maximum_need<=100&&maximum_fatigue<=100);
}
