#pragma once
#include "world.hpp"
#include <algorithm>

namespace genesis::hydration {
// Candidate need-point model, not a physical water-volume conversion.
// Only call after the existing paid meal transaction. Generic food,
// stored meat and dried rations have unknown moisture and receive no
// credit until their composition is represented by authoritative stock.
inline constexpr unsigned food_moisture_rules_version=1;
enum class MealSource : std::uint8_t { unknown, freshly_caught_fish, dried };
inline constexpr unsigned moisture_points(MealSource source) noexcept {
    return source==MealSource::freshly_caught_fish?3u:0u;
}
inline unsigned after_paid_meal(Citizen& recipient,MealSource source) noexcept {
    if(recipient.action!=Action::eat)return 0;
    const auto relief=std::min<unsigned>(recipient.thirst,moisture_points(source));
    recipient.thirst=static_cast<std::uint8_t>(recipient.thirst-relief);
    return relief;
}
}
