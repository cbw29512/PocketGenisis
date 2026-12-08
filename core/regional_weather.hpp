#pragma once
#include "world.hpp"
#include "probability.hpp"
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#include "annual_world_policy.hpp"
#endif

namespace genesis::regional_weather {
// A compact fictional climate candidate: 60 regions, each 10x10 tiles,
// 30 simulated minutes per weather interval at the current 1s tick rate.
// (This is 30 real minutes equivalent, not an in-world solar clock.)
inline constexpr unsigned region_size=10;
inline constexpr unsigned columns=(width+region_size-1)/region_size;
inline constexpr unsigned rows=(height+region_size-1)/region_size;
inline constexpr std::uint64_t interval=1800;
enum class Kind : std::uint8_t { normal,dry,drought,rain };
struct Rates {unsigned food,water,wood;};
inline constexpr std::array<Rates,4> rates{{{100,100,100},{70,60,75},{40,20,50},{120,150,110}}};
inline constexpr Kind classify(unsigned roll,unsigned season_index) noexcept {
    // Summer is more drought-prone; winter growth still follows the
    // authoritative seasonal baseline. No weather can override winter zero.
    const unsigned drought=season_index==1?15:5;
    const std::array<unsigned,4> faces{{drought,20,60-drought,20}};
    constexpr std::array<Kind,4> outcomes{{Kind::drought,Kind::dry,Kind::normal,Kind::rain}};
    std::size_t selected{};
    // Retain the historical invalid-face fallback (rain).
    return probability::select_face<100>(faces,roll,selected)?outcomes[selected]:Kind::rain;
}
inline constexpr unsigned region(std::size_t tile) noexcept {
    // Invalid tile indices map to an explicit sentinel, never a region slot.
    if(tile>=std::size_t(width)*height)return columns*rows;
    return unsigned(tile/width)/region_size*columns+unsigned(tile%width)/region_size;
}
// Derived cache only. Rebuild from immutable seed, current tick and rule
// version after reload; no extra canonical RNG draws or saved timers.
struct Cache {
    std::uint64_t seed{};
    mutable std::uint64_t epoch=std::numeric_limits<std::uint64_t>::max();
    mutable std::array<Kind,columns*rows> regions{};
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    // Same derived annual outcome, never a second independent event.
    mutable annual_policy::Cache annual{};
    annual_world::Rates annual_rates(std::uint64_t tick) const noexcept {
        return annual.at(seed,tick);
    }
    unsigned annual_food_percent(std::uint64_t tick) const noexcept {
        return annual_rates(tick).food;
    }
#endif
    explicit Cache(std::uint64_t world_seed) noexcept:seed(world_seed){}
    void refresh(std::uint64_t tick) const noexcept {
        const auto e=tick/interval;
        if(epoch==e) return;
        const auto global=calendar::global_season(tick);
        Rng weather{seed^0x5745415448455231ULL^e};
        for(unsigned index=0;index<regions.size();++index) {
            // Region center selects the hemisphere. Draw order is unchanged.
            const unsigned center=(index/columns)*region_size+region_size/2;
            const auto row=center<height?center:height-1;
            const auto local=calendar::simulation_from_global(global,row,height);
            std::uint32_t roll{};weather.bounded(100,roll);
            regions[index]=classify(roll,local);
        }
        epoch=e;
    }
    Kind at(std::uint64_t tick,std::size_t tile) const noexcept {
        const auto index=region(tile);
        if(index>=regions.size())return Kind::normal;
        refresh(tick);
        return regions[index];
    }
};
inline constexpr unsigned modify(unsigned base,unsigned percent) noexcept {
    return base*percent/100;
}
}
