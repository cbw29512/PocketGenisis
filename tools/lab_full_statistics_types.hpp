#pragma once
#include "lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../core/admission_headroom.hpp"
#include "../core/annual_world_event.hpp"
#include <array>
#include <cstdint>
#include <string>

namespace genesis::lab::full_engine {
inline constexpr std::uint64_t default_cadence=60;
struct HistorySummary {
    std::uint64_t external_count{};
    std::array<std::uint64_t,death_cause_count> external_causes{};
};
struct YearRow {
    std::uint64_t requested_seed{},accepted_seed{},admission_attempts{};
    std::uint64_t year{},tick{},cadence{};
    std::uint64_t living{},peak{},births{},deaths{},pregnancies{},lost_gestations{},archive_count{};
    std::uint64_t external_archive_count{},resident_archive_count{};
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    std::uint64_t created{},genesis_count{};
#endif
    std::uint64_t starvation{},dehydration{},old_age{},childbirth{},disease{},parental_childbirth{};
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    std::uint64_t wildlife_deaths{};
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
    std::uint64_t accident_deaths{},violence_deaths{},warfare_deaths{},disaster_deaths{};
#endif
    std::uint64_t infants{},children{},adolescents{},adults{},elders{};
    std::uint64_t active_remaining{},history_remaining{},gestation_remaining{};
    std::uint64_t food{},water{},wood{},stone{},wildlife{},fish{};
    std::uint64_t discoveries{},research_attempts{},research_successes{};
    std::uint64_t research_failures{},research_abandoned{},research_active{},research_contributors{};
    std::uint64_t research_active_max{},research_active_sum{};
    std::uint64_t annual_attempts{},annual_failures{},annual_advances{};
    std::uint64_t configured_ppm{},effective_ppm{};
    std::uint64_t portable_consumed_food{},portable_consumed_water{},portable_spoiled_food{};
    std::uint64_t meals{},cooking_wood{},stored_food{},food_deposited{},food_withdrawn{},food_spoiled{};
    std::uint64_t ecology_food{},ecology_water{},ecology_meals{},ecology_hunted{},ecology_predation{};
    std::uint64_t fish_births{},fish_deaths{},fish_caught{},livestock_meat{},crop_harvests{};
    std::uint64_t crop_drought_losses{},crop_spoilage_losses{},hunt_attempts{},hunt_successes{};
    std::uint16_t rules_id{};
    std::uint64_t mechanic_bits{};
    std::uint64_t first_discoveries{},upgrades{},research_labor_completed{};
    std::uint64_t rediscoveries{},losses{},teachings{},abandoned_labor{};
    std::uint64_t material_wood{},material_stone{},material_food{};
    std::uint32_t world_event_roll{};
    std::uint64_t world_event_tick{};
    unsigned world_event_duration_years{};
    unsigned world_event_food_percent{100},world_event_water_percent{100},world_event_wood_percent{100};
    unsigned world_event_fish_percent{100},world_event_wildlife_percent{100};
    unsigned world_event_disease_percent{100},world_event_winter_percent{100};
    unsigned world_event_summer_percent{100},world_event_livestock_percent{100};
    bool world_event_evaluated{},world_event_enabled{};
    const char* world_event_selected{};
    const char* world_event_outcome{};
    const char* world_event_category{};
    std::uint64_t crop_units{},dried_units{},drying_failed{};
    std::uint64_t fresh_deposited{},dried_completed{},fresh_spoiled{},dried_spoiled{};
    const char* status{};
    const char* capacity_limit{};
};
inline const char* event_category_name(annual_world::Category category) noexcept {
    switch(category) {
    case annual_world::Category::normal:return "normal";
    case annual_world::Category::favorable:return "favorable";
    case annual_world::Category::unfavorable:return "unfavorable";
    case annual_world::Category::neutral:return "neutral";
    case annual_world::Category::exceptional:return "exceptional";
    }
    return "invalid";
}
inline const char* capacity_limit(const AdmissionHeadroom& headroom) noexcept {
    if(!headroom.valid)return "invalid";
    const bool active=!headroom.active_remaining,history=!headroom.history_remaining;
    if(active&&history)return "active+history";
    if(active)return "active";
    if(history)return "history";
    return "";
}
}
