#pragma once
#include <cstdint>

namespace genesis::family_rules {
// Versioned host experiment. All thresholds are integer parameters.
// No new probability draws are introduced by a rejected opportunity.
inline constexpr std::uint16_t version=4;
inline constexpr unsigned opportunity_pulses=12; // 1/6 of a simulated year
inline constexpr int resource_radius=8,meeting_radius=2,search_radius=8;
inline constexpr unsigned minimum_health=50,maximum_need=24;
inline constexpr unsigned maximum_fatigue=71,minimum_stock=12;
inline constexpr unsigned minimum_carried=1;
inline constexpr unsigned minimum_drive_chance=5,drive_chance_span=40;
inline constexpr unsigned dice_faces=1000;
// Evidence-informed integer calibration; values remain independently tunable.
inline constexpr unsigned base_conception_faces=500;
inline constexpr unsigned nutrition_days_per_year=360;
inline constexpr unsigned nutrition_mild_hunger=48,nutrition_severe_hunger=72;
inline constexpr unsigned nutrition_recovery_hunger=24;
inline constexpr unsigned nutrition_mild_loss_per_day=1,nutrition_severe_loss_per_day=2;
inline constexpr unsigned nutrition_recovery_per_day=1;
inline constexpr unsigned nutrition_conception_odds_floor_bps=9100;
inline constexpr unsigned nutrition_disease_max_percent=200;
inline constexpr unsigned nutrition_starvation_max_percent=150;
inline constexpr unsigned nutrition_birth_risk_per_missing_point=1;
inline constexpr std::uint64_t identity_parameters[]={
    version,opportunity_pulses,resource_radius,meeting_radius,search_radius,
    minimum_health,maximum_need,maximum_fatigue,minimum_stock,minimum_carried,
    minimum_drive_chance,drive_chance_span,dice_faces,base_conception_faces,
    nutrition_days_per_year,nutrition_mild_hunger,nutrition_severe_hunger,
    nutrition_recovery_hunger,nutrition_mild_loss_per_day,
    nutrition_severe_loss_per_day,nutrition_recovery_per_day,
    nutrition_conception_odds_floor_bps,nutrition_disease_max_percent,nutrition_starvation_max_percent,
    nutrition_birth_risk_per_missing_point
};
static_assert(base_conception_faces<=dice_faces&&nutrition_days_per_year>0&&
              nutrition_conception_odds_floor_bps<=10000&&nutrition_disease_max_percent>=100&&nutrition_starvation_max_percent>=100,
              "invalid demographic calibration");
static_assert(dice_faces==1000,"Conception uses a D1000 and basis-point fertility");
static_assert(opportunity_pulses>0&&meeting_radius>0&&search_radius>=meeting_radius&&resource_radius>0);
static_assert(minimum_drive_chance+drive_chance_span<=100&&minimum_health<=100&&maximum_need<=100&&maximum_fatigue<=100);
static_assert(nutrition_mild_hunger<nutrition_severe_hunger&&nutrition_severe_hunger<=100&&nutrition_recovery_hunger<nutrition_mild_hunger);
}
