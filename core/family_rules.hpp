#pragma once
#include <cstdint>

namespace genesis::family_rules {
// Versioned host experiment. All thresholds are integer parameters.
// No new probability draws are introduced by a rejected opportunity.
inline constexpr std::uint16_t version=1;
inline constexpr unsigned opportunity_pulses=12; // 1/6 of a simulated year
inline constexpr int resource_radius=8,meeting_radius=2,search_radius=8;
inline constexpr unsigned minimum_health=50,maximum_need=24;
inline constexpr unsigned maximum_fatigue=71,minimum_stock=12;
inline constexpr unsigned minimum_carried=1;
inline constexpr unsigned minimum_drive_chance=5,drive_chance_span=40;
inline constexpr unsigned dice_faces=1000;
}
