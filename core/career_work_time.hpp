#pragma once
#include <array>
#include <cstdint>
#include <limits>
namespace genesis::career::work_time {
// Paid action ticks are not FTE years, XP or permanent employment.
inline constexpr unsigned first_role=4,last_role=8;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=3;
inline constexpr std::array<unsigned,7> roles{{4,5,6,7,8,9,10}};
#else
inline constexpr unsigned version=1;
inline constexpr std::array<unsigned,5> roles{{4,5,6,7,8}};
#endif
// Stable external role IDs need not be contiguous. Only actually admitted
// paid tasks enter these counters, including completed wound care in MVP.
inline constexpr std::size_t index(unsigned role) noexcept {
    for(std::size_t i=0;i<roles.size();++i)if(roles[i]==role)return i;
    return roles.size();
}
inline constexpr bool tracked(unsigned role) noexcept{return index(role)<roles.size();}
struct Book {
    std::array<std::uint64_t,roles.size()> ticks{};
    std::uint64_t last_tick{};
};
inline constexpr std::size_t wire_bytes=8*(roles.size()+1);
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
    const auto at=index(role);
    return at<roles.size()&&tick>b.last_tick&&b.ticks[at]!=UINT64_MAX;
}
inline bool credit(Book& b,unsigned role,std::uint64_t tick) noexcept {
    if(!can_credit(b,role,tick))return false;
    ++b.ticks[index(role)];b.last_tick=tick;return true;
}
}
