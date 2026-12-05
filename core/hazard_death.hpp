#pragma once
#include "injury.hpp"
#include "world.hpp"

namespace genesis::hazard_death {
// Reserved extension codes. Do not cast into DeathCause until all existing
// archive codecs, indexes and reporting paths support the new schema.
enum class Cause : std::uint8_t {
    invalid=0, wildlife=7, accident=8, violence=9, warfare=10, disaster=11
};
inline constexpr Cause from_source(injury::Source source) noexcept {
    switch(source){
    case injury::Source::wildlife:return Cause::wildlife;
    case injury::Source::accident:return Cause::accident;
    case injury::Source::violence:return Cause::violence;
    case injury::Source::warfare:return Cause::warfare;
    case injury::Source::disaster:return Cause::disaster;
    default:return Cause::invalid;
    }
}
struct Record {
    // event_id is scoped to the world; one fatality per Pixel identity.
    std::uint64_t event_id{},tick{},pixel_id{};
    std::uint16_t x{},y{};
    Cause cause{};
    std::uint8_t health_before{},health_after{},damage{};
};
inline constexpr bool valid(const Record& r) noexcept {
    return r.event_id&&r.tick&&r.pixel_id>=3&&r.x<width&&r.y<height&&
        unsigned(r.cause)>=7&&unsigned(r.cause)<=11&&
        r.health_before>0&&r.health_before<=100&&!r.health_after&&
        r.damage==r.health_before;
}
// Only a lethal receipt matching a live, non-protected mortal at the
// application boundary is admissible. No mutation or archive insertion.
inline bool propose(const Citizen& citizen,std::uint64_t event_id,
                    std::uint64_t tick,const injury::Receipt& receipt,
                    bool protected_target,Record& result) noexcept {
    result={};
    if(protected_target||citizen.id<3||citizen.birth_tick>tick||
       receipt.outcome!=injury::Outcome::fatal||
       receipt.health_before!=citizen.health||receipt.health_before>100||
       !receipt.health_before||receipt.health_after||
       receipt.damage!=receipt.health_before)return false;
    Record candidate{event_id,tick,citizen.id,citizen.x,citizen.y,
        from_source(receipt.source),static_cast<std::uint8_t>(receipt.health_before),
        0,static_cast<std::uint8_t>(receipt.damage)};
    if(!valid(candidate))return false;
    result=candidate;return true;
}
}
