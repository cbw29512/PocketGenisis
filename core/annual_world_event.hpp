#pragma once
#include "world.hpp"

namespace genesis::annual_world {
// One categorical outcome per world-year. Provisional game frequencies,
// not measured Earth statistics. Preserve the original meteor odds.
enum class Kind : std::uint8_t { normal, fragment, damaging_fall, mild, harsh, sky_display };
struct Event {
    std::uint64_t year{},tick{};
    Kind kind{};
    std::uint16_t tile{},units{};
    std::uint32_t roll{};
};
inline constexpr std::uint64_t year_at(std::uint64_t tick) noexcept {
    return tick?(tick-1)/ticks_per_year+1:0;
}
inline constexpr Kind classify(unsigned roll) noexcept {
    return roll==0?Kind::damaging_fall:roll<20?Kind::fragment:
        roll<1020?Kind::mild:roll<2020?Kind::harsh:roll<3020?Kind::sky_display:Kind::normal;
}
inline constexpr unsigned food_percent(Kind k) noexcept {
    return k==Kind::mild?105u:k==Kind::harsh?95u:100u;
}
inline constexpr const char* name(Kind k) noexcept {
    switch(k){
    case Kind::normal:return "normal";
    case Kind::fragment:return "meteor_fragment";
    case Kind::damaging_fall:return "damaging_meteor";
    case Kind::mild:return "favorable_growing_conditions";
    case Kind::harsh:return "unfavorable_growing_conditions";
    case Kind::sky_display:return "beautiful_sky_display";
    }
    return "invalid";
}
// Public storytelling is separate from mechanical selection. Derive a
// repeatable headline from the event identity without touching world RNG.
inline const char* headline(std::uint64_t seed,const Event& e) noexcept {
    static constexpr const char* titles[][4]={
        {"A Year Like Any Other","The Turning of the Seasons","An Ordinary Chapter","Life Goes On"},
        {"A Gift from the Stars","The Wandering Star","Iron from the Heavens","A Celestial Arrival"},
        {"The Fallen Star","The Day the Earth Shook","The Skyfire Impact","A Scar upon the Land"},
        {"The Season of Plenty","The Green Fortune","The Gift of Growth","The Gentle Seasons"},
        {"The Lean Season","The Withering Year","The Trial of the Fields","The Season of Scarcity"},
        {"The Painted Sky","The Heavens in Color","A Canvas Above","The Sky's Quiet Wonder"}
    };
    const auto k=static_cast<unsigned>(e.kind);
    if(k>=sizeof(titles)/sizeof(titles[0]))return "Unknown Event";
    Rng presentation{seed^UINT64_C(0x4348524f4e49434c)};
    Rng variant{presentation.next()^e.year^(std::uint64_t(k)<<32)};
    std::uint32_t choice{};variant.bounded(4,choice);
    return titles[k][choice];
}
inline Event schedule(std::uint64_t seed,std::uint64_t year) noexcept {
    if(!year||year>std::numeric_limits<std::uint64_t>::max()/ticks_per_year)return {};
    Rng identity{seed^UINT64_C(0x4d4554454f523031)};
    Rng outcome{identity.next()^year};
    Event e{};e.year=year;
    outcome.bounded(20000,e.roll);e.kind=classify(e.roll);
    // Date selection cannot change the event outcome or shared RNG.
    Rng clock{seed^UINT64_C(0x574f524c44444154)};
    Rng date{clock.next()^year};
    std::uint32_t offset{};
    date.bounded(static_cast<std::uint32_t>(ticks_per_year),offset);
    e.tick=(year-1)*ticks_per_year+offset+1;
    if(e.kind==Kind::fragment||e.kind==Kind::damaging_fall){
        std::uint32_t tile{},units{};
        outcome.bounded(width*height,tile);outcome.bounded(8,units);
        e.tile=static_cast<std::uint16_t>(tile);e.units=static_cast<std::uint16_t>(units+1);
    }
    return e;
}
inline bool valid(const Event& e) noexcept {
    if(!e.year||year_at(e.tick)!=e.year||e.roll>=20000||e.kind!=classify(e.roll))return false;
    if(e.kind==Kind::fragment||e.kind==Kind::damaging_fall)
        return e.tile<width*height&&e.units>=1&&e.units<=8;
    return !e.tile&&!e.units;
}
inline unsigned active_food_percent(const Event& e,std::uint64_t tick) noexcept {
    return e.year==year_at(tick)&&tick>=e.tick?food_percent(e.kind):100u;
}
}
