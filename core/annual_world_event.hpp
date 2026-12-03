#pragma once
#include "world.hpp"
#include "annual_world_catalog.hpp"

namespace genesis::annual_world {
enum class Kind : std::uint8_t { normal, fragment, damaging_fall, mild, harsh, sky_display };
struct Event {
    std::uint64_t year{},tick{};
    Kind kind{};
    std::uint16_t tile{},units{};
    std::uint32_t roll{};
    std::uint8_t severity{};
};
inline constexpr std::uint64_t year_at(std::uint64_t tick) noexcept {
    return tick?(tick-1)/ticks_per_year+1:0;
}
inline constexpr Kind classify(unsigned roll,unsigned severity=0) noexcept {
    const auto& d=effective(roll);
    switch(d.category){
    case Category::favorable:return Kind::mild;
    case Category::unfavorable:return Kind::harsh;
    case Category::neutral:return Kind::sky_display;
    case Category::exceptional:return severity==0?Kind::damaging_fall:Kind::fragment;
    default:return Kind::normal;
    }
}
inline constexpr const char* name(const Event& e) noexcept {
    return e.kind==Kind::damaging_fall?"damaging_meteor":
           e.kind==Kind::fragment?"meteor_fragment":effective(e.roll).id;
}
inline const char* headline(std::uint64_t seed,const Event& e) noexcept {
    // No presentation draw can alter the gameplay RNG.
    Rng presentation{seed^UINT64_C(0x4348524f4e49434c)};
    Rng variant{presentation.next()^e.year^(std::uint64_t(e.roll)<<32)};
    std::uint32_t choice{};variant.bounded(2,choice);
    if(e.kind==Kind::damaging_fall)return choice?"The Skyfire Impact":"The Fallen Star";
    const auto& d=effective(e.roll);return choice?d.alternate:d.title;
}
inline Event schedule(std::uint64_t seed,std::uint64_t year) noexcept {
    if(!year||year>std::numeric_limits<std::uint64_t>::max()/ticks_per_year)return {};
    Rng identity{seed^UINT64_C(0x574f524c44443130)};
    Rng outcome{identity.next()^year};
    Event e{};e.year=year;
    outcome.bounded(faces,e.roll);
    // Severity is conditional on the one meteor face, not another
    // opportunity to select an annual event.
    if(effective(e.roll).category==Category::exceptional){
        std::uint32_t severity{},tile{},units{};
        outcome.bounded(20,severity);outcome.bounded(width*height,tile);outcome.bounded(8,units);
        e.severity=static_cast<std::uint8_t>(severity);
        e.tile=static_cast<std::uint16_t>(tile);e.units=static_cast<std::uint16_t>(units+1);
    }
    e.kind=classify(e.roll,e.severity);
    Rng clock{seed^UINT64_C(0x574f524c44444154)};
    Rng date{clock.next()^year};
    std::uint32_t offset{};date.bounded(static_cast<std::uint32_t>(ticks_per_year),offset);
    e.tick=(year-1)*ticks_per_year+offset+1;
    return e;
}
inline bool valid(const Event& e) noexcept {
    if(!e.year||year_at(e.tick)!=e.year||e.roll>=faces||e.kind!=classify(e.roll,e.severity))return false;
    if(e.kind==Kind::fragment||e.kind==Kind::damaging_fall)
        return e.severity<20&&e.tile<width*height&&e.units>=1&&e.units<=8;
    return !e.tile&&!e.units&&!e.severity;
}
// Compare explicit fields, not padding or a compiler-specific object image.
inline constexpr bool same(const Event& a,const Event& b) noexcept {
    return a.year==b.year&&a.tick==b.tick&&a.kind==b.kind&&
           a.tile==b.tile&&a.units==b.units&&a.roll==b.roll&&a.severity==b.severity;
}
inline bool matches_seed(const Event& e,std::uint64_t seed,std::uint64_t tick) noexcept {
    const auto year=year_at(tick);
    return same(e,year?schedule(seed,year):Event{});
}
inline std::uint64_t duration_ticks(const Event& e) noexcept {
    return std::uint64_t(effective(e.roll).duration_years)*ticks_per_year;
}
inline bool ongoing(const Event& e,std::uint64_t tick) noexcept {
    return e.year&&tick>=e.tick&&tick-e.tick<duration_ticks(e);
}
inline std::uint64_t expiry_tick(const Event& e) noexcept {
    const auto duration=duration_ticks(e);
    if(!duration)return 0;
    const auto limit=std::numeric_limits<std::uint64_t>::max();
    return duration>limit-e.tick?limit:e.tick+duration;
}
inline const Definition& active(const Event& e,std::uint64_t tick) noexcept {
    return ongoing(e,tick)?effective(e.roll):catalog[0];
}
struct Rates {
    unsigned food=100,water=100,wood=100,fish_births=100,wild_births=100,disease_exposure=100;
    unsigned winter_forage=100,summer_evaporation=100,livestock_births=100;
};
// Combine signed percentage-point deviations from baseline, once per
// active event. Opposite five-percent modifiers cancel exactly.
inline Rates combine(const std::array<Event,max_duration_years()+1>& events,
                     std::uint64_t tick) noexcept {
    std::int64_t food=100,water=100,wood=100,fish=100,wild=100,disease=100,winter=100,summer=100,livestock=100;
    for(const auto& e:events){
        if(!ongoing(e,tick))continue;
        const auto& d=effective(e.roll);
        food+=std::int64_t(d.food)-100;water+=std::int64_t(d.water)-100;
        wood+=std::int64_t(d.wood)-100;fish+=std::int64_t(d.fish_births)-100;
        wild+=std::int64_t(d.wild_births)-100;disease+=std::int64_t(d.disease_exposure)-100;
        winter+=std::int64_t(d.winter_forage)-100;summer+=std::int64_t(d.summer_evaporation)-100;
        livestock+=std::int64_t(d.livestock_births)-100;
    }
    const auto nonnegative=[](std::int64_t value) noexcept {
        return static_cast<unsigned>(value>0?value:0);
    };
    return {nonnegative(food),nonnegative(water),nonnegative(wood),
            nonnegative(fish),nonnegative(wild),nonnegative(disease),nonnegative(winter),nonnegative(summer),nonnegative(livestock)};
}
// A derived cache, not a new RNG stream or persisted event ledger.
// Rebuild after restart using immutable seed and calendar identity.
struct RateCache {
    std::uint64_t seed{},year{},valid_from{},next_change{};
    std::array<Event,max_duration_years()+1> events{};
    Rates rates{};
    bool ready{};
    const Rates& at(std::uint64_t world_seed,std::uint64_t now) noexcept {
        // Hot path: reuse the exact rates until a start, expiry or new year.
        // No division, catalog scan, RNG or allocation per tile.
        if(ready&&seed==world_seed&&now>=valid_from&&now<next_change)return rates;
        const auto current=year_at(now);
        if(!ready||seed!=world_seed||year!=current){
            seed=world_seed;year=current;events={};
            for(std::size_t i=0;i<events.size()&&i<current;++i)
                events[i]=schedule(seed,current-i);
        }
        rates=combine(events,now);valid_from=now;ready=true;
        const auto limit=std::numeric_limits<std::uint64_t>::max();
        next_change=current>(limit-1)/ticks_per_year?limit:current*ticks_per_year+1;
        for(const auto& e:events){
            if(!e.year||!duration_ticks(e))continue;
            if(e.tick>now&&e.tick<next_change)next_change=e.tick;
            const auto expiry=expiry_tick(e);
            if(expiry>now&&expiry<next_change)next_change=expiry;
        }
        return rates;
    }
};
inline Rates rates_at(std::uint64_t seed,std::uint64_t tick) noexcept {
    RateCache cache{};return cache.at(seed,tick);
}
// Adjust recruitment requests only, before the caller applies actual food,
// water, adult and habitat constraints. Fractional expected births use a
// stable hashed remainder; no new annual event or shared RNG draw.
inline unsigned recruitment(unsigned requested,unsigned percent,
                            std::uint64_t tick,std::size_t tile,unsigned species) noexcept {
    if(percent==100||!requested)return requested;
    const auto scaled=std::uint64_t(requested)*percent;
    Rng rounding{tick^((std::uint64_t(tile)+1)*UINT64_C(0x9e3779b97f4a7c15))^
        ((std::uint64_t(species)+1)*UINT64_C(0xbf58476d1ce4e5b9))^UINT64_C(0x4252454544414e4e)};
    std::uint32_t remainder{};rounding.bounded(100,remainder);
    return static_cast<unsigned>(scaled/100+unsigned(remainder<scaled%100));
}
inline unsigned active_food_percent(const Event& e,std::uint64_t tick) noexcept {
    return active(e,tick).food;
}
}
