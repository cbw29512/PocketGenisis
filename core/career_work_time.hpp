#pragma once
#include <array>
#include <cstdint>
#include <limits>
namespace genesis::career::work_time {
// Paid action ticks are not FTE years, XP or permanent employment.
inline constexpr unsigned first_role=4,last_role=8,version=1;
struct Book {
    std::array<std::uint64_t,last_role-first_role+1> ticks{};
    std::uint64_t last_tick{};
};
inline constexpr std::size_t wire_bytes=8*(last_role-first_role+2);
inline bool valid(const Book& b,std::uint64_t id,std::uint64_t arrival,
                  unsigned initial_age,std::uint64_t year,std::uint64_t observed) noexcept {
    std::uint64_t total=0;
    for(auto n:b.ticks){if(n>UINT64_MAX-total)return false;total+=n;}
    if(!total)return !b.last_tick;
    if(id<3||!year||!b.last_tick||b.last_tick>observed)return false;
    const auto years=initial_age<18?18-initial_age:0;
    if(years&&year>(UINT64_MAX-arrival)/years)return false;
    const auto adult=arrival+years*year;
    const auto first=adult?adult:1;
    return b.last_tick>=first&&total<=b.last_tick-first+1;
}
inline bool can_credit(const Book& b,unsigned role,std::uint64_t tick) noexcept {
    return role>=first_role&&role<=last_role&&tick>b.last_tick&&b.ticks[role-first_role]!=UINT64_MAX;
}
inline bool credit(Book& b,unsigned role,std::uint64_t tick) noexcept {
    if(!can_credit(b,role,tick))return false;
    ++b.ticks[role-first_role];b.last_tick=tick;return true;
}
}
