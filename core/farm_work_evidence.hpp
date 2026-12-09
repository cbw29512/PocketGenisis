#pragma once
#include <cstdint>
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "food_barter.hpp"
#endif

namespace genesis::farm_work {
// Successful work only; field quantities are raw units, not earnings.
// A lesson is tied to the actual learner who received a new lesson bit.
struct Receipt {
    std::uint64_t tick{},actor_id{},learner_id{};
    unsigned site_slot{},tile{},task{},stage_before{},stage_after{};
    unsigned food_before{},food_after{},water_before{},water_after{};
    std::uint64_t community{};
    unsigned retained_level{};
    bool actor_knows{};
    unsigned lesson_mask{},role_id{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    food_barter::Receipt barter{};
#endif
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline void record(const Receipt& receipt) noexcept {
    if(sink)sink(context,receipt);
}
}
