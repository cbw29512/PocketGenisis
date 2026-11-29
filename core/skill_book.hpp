#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
namespace genesis::skills {
// Stable registry IDs. Inactive IDs are reserved, not executable skills.
enum class Id : std::uint16_t { none=0,gathering=1,farming=2,cooking=3,hunting=4,
    fishing=5,carpentry=6,masonry=7,boatwright=8,blacksmith=9,navigation=10,
    driving=11,scuba=12,aviation=13,engineering=14,medicine=15,
    programming=16,spacecraft_piloting=17 };
inline constexpr unsigned capacity=8,max_xp=60000;
struct Entry {Id id{};std::uint16_t xp{};std::uint8_t remainder{};};
using Book=std::array<Entry,capacity>;
inline constexpr bool enabled(Id id) noexcept {return id==Id::gathering;}
inline constexpr unsigned level(unsigned xp) noexcept {
    return xp>=60000?5:xp>=40000?4:xp>=25000?3:xp>=10000?2:xp>=2000?1:0;
}
inline bool valid(const Book& b) noexcept {
    bool empty=false;
    for(unsigned i=0;i<b.size();++i){
        const auto& e=b[i];
        if(e.id==Id::none){if(e.xp||e.remainder)return false;empty=true;continue;}
        if(empty||!enabled(e.id)||!e.xp||e.xp>max_xp||e.remainder>=20||(!level(e.xp)&&e.remainder))return false;
        for(unsigned j=0;j<i;++j)if(b[j].id==e.id)return false;
    }
    return true;
}
inline const Entry* find(const Book& b,Id id) noexcept {
    if(!enabled(id))return nullptr;
    for(const auto& e:b)if(e.id==id)return &e;
    return nullptr;
}
inline Entry* find(Book& b,Id id) noexcept {
    if(!enabled(id))return nullptr;
    for(auto& e:b)if(e.id==id)return &e;
    return nullptr;
}
inline unsigned experience(const Book& b,Id id) noexcept {
    const auto* e=find(b,id);return e?e->xp:0;
}
inline bool award(Book& b,Id id,unsigned xp,unsigned ceiling=max_xp) noexcept {
    if(!enabled(id)||!xp||ceiling>max_xp||!ceiling)return false;
    auto* e=find(b,id);
    if(!e){for(auto& slot:b)if(slot.id==Id::none){e=&slot;e->id=id;break;}}
    if(!e||e->xp>=ceiling)return false;
    e->xp=static_cast<std::uint16_t>(e->xp+std::min(xp,ceiling-e->xp));
    return true;
}
inline bool yield_bonus(Book& b,Id id) noexcept {
    auto* e=find(b,id);if(!e)return false;
    const auto total=unsigned(e->remainder)+level(e->xp);
    e->remainder=static_cast<std::uint8_t>(total%20);
    return total>=20;
}
}
