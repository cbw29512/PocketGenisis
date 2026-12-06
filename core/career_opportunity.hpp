#pragma once
#include <cstdint>

namespace genesis::career {
// Availability describes the local workplace, not the world's calendar.
// A discovery is insufficient without operational deployment and access.
enum class Opportunity : std::uint8_t {
    not_established, temporarily_blocked, operational, permanently_closed
};
struct TechnologyEvidence {
    bool executable_role{}, retained_knowledge{}, operational_facility{};
    bool reachable{}, temporarily_blocked{}, closure_confirmed{};
};
inline constexpr Opportunity opportunity(const TechnologyEvidence& e) noexcept {
    if(e.closure_confirmed)return Opportunity::permanently_closed;
    if(!e.executable_role||!e.retained_knowledge||!e.operational_facility)
        return Opportunity::not_established;
    if(!e.reachable||e.temporarily_blocked)return Opportunity::temporarily_blocked;
    return Opportunity::operational;
}
inline constexpr bool valid(Opportunity state) noexcept {
    return unsigned(state)<=unsigned(Opportunity::permanently_closed);
}
}
