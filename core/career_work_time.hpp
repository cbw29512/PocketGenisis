#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include "career_opportunity.hpp"
namespace genesis::career::work_time {
// Paid action ticks are not FTE years, XP or permanent employment.
inline constexpr unsigned first_role=4,last_role=8;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=21;
// Append stable teacher ID without shifting existing paid counters. ID 12 is not yet an active role.
inline constexpr std::array<unsigned,20> roles{{4,5,6,7,8,9,10,2,3,1,11,13,14,15,16,17,18,19,20,21}};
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Primary occupation is not the last paid task. Supplemental work
    // earns its own credit without changing this durable designation.
    std::uint16_t occupation{},last_role{};
    std::uint64_t occupation_since{},retired_since{},support_site{};
#endif
};
inline constexpr std::size_t wire_bytes=8*(roles.size()+1)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +4+3*8
#endif
    ;
inline bool valid(const Book& b,std::uint64_t id,std::uint64_t arrival,
                  unsigned initial_age,std::uint64_t year,std::uint64_t observed) noexcept {
    std::uint64_t total=0;
    for(auto n:b.ticks){if(n>UINT64_MAX-total)return false;total+=n;}
    if(!total)return !b.last_tick
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&!b.occupation&&!b.occupation_since&&!b.last_role&&!b.retired_since&&!b.support_site
#endif
        ;
    if(id<3||!year||!b.last_tick||b.last_tick>observed)return false;
    const auto years=initial_age<18?18-initial_age:0;
    if(years&&year>(UINT64_MAX-arrival)/years)return false;
    const auto adult=arrival+years*year;
    const auto first=adult?adult:1;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!tracked(b.last_role)||!b.ticks[index(b.last_role)])return false;
    if(b.occupation){
        if(!tracked(b.occupation)||!b.ticks[index(b.occupation)]||
           b.occupation_since<first||b.occupation_since>b.last_tick)return false;
    }else if(b.occupation_since)return false;
    if(bool(b.retired_since)!=bool(b.support_site)||
       (b.retired_since&&(b.occupation||b.retired_since<b.last_tick||
        b.retired_since>observed||b.support_site>=b.retired_since)))return false;
#endif
    return b.last_tick>=first&&total<=b.last_tick-first+1;
}
inline bool can_credit(const Book& b,unsigned role,std::uint64_t tick) noexcept {
    const auto at=index(role);
    return at<roles.size()&&tick>b.last_tick&&b.ticks[at]!=UINT64_MAX
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&!b.retired_since
#endif
        ;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A confirmed permanent workplace closure releases the occupation,
// not earned experience. Temporary loss of inputs or access must not call this.
inline bool displace(Book& b,unsigned role) noexcept {
    if(!tracked(role)||b.occupation!=role||!b.occupation_since)return false;
    b.occupation=0;b.occupation_since=0;return true;
}
// Only an authoritative permanent closure can displace an occupation.
inline bool displace_on_closure(Book& b,unsigned role,Opportunity state) noexcept {
    return state==Opportunity::permanently_closed&&displace(b,role);
}
// Superseding technologies use the same occupation mutation as ruin,
// but only after their owner proves that the old labor is fully replaced.
inline bool displace_on_replacement(Book& b,unsigned role,const ReplacementEvidence& e) noexcept {
    return confirms_replacement_closure(e)&&
        displace_on_closure(b,role,Opportunity::permanently_closed);
}
inline bool retire(Book& b,unsigned role,std::uint64_t tick,std::uint64_t site) noexcept {
    if(b.retired_since||b.support_site||!site||site>=tick||tick<b.last_tick||!displace(b,role))return false;
    b.retired_since=tick;b.support_site=site;return true;
}
inline bool resume(Book& b) noexcept {
    if(!b.retired_since||!b.support_site||b.occupation||b.occupation_since)return false;
    b.retired_since=b.support_site=0;return true;
}
// Only a real paid workplace appointment may establish a new occupation.
// Callers must have verified a vacant physical site and unique primary
// membership. Ordinary helper tasks never invoke this operation.
inline bool appoint_occupation(Book& b,unsigned role,std::uint64_t tick) noexcept {
    if(b.retired_since||!tracked(role)||!b.ticks[index(role)]||!tick||b.last_tick!=tick||
       b.last_role!=role||!b.occupation||!b.occupation_since||b.occupation_since>tick)return false;
    if(b.occupation!=role){b.occupation=static_cast<std::uint16_t>(role);b.occupation_since=tick;}
    return true;
}
#endif
inline bool credit(Book& b,unsigned role,std::uint64_t tick) noexcept {
    if(!can_credit(b,role,tick))return false;
    ++b.ticks[index(role)];b.last_tick=tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    b.last_role=static_cast<std::uint16_t>(role);
    if(!b.occupation){b.occupation=static_cast<std::uint16_t>(role);b.occupation_since=tick;}
#endif
    return true;
}
}
