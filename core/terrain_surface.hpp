#pragma once
#include "terrain_probe.hpp"
#include "hydrology.hpp"
#include <array>
#include <cstdint>

namespace genesis::terrain_surface {
inline constexpr std::size_t tile_count=std::size_t(width)*height;
inline constexpr std::uint16_t rules_id=1;
inline constexpr std::uint8_t default_sea_level=104;
inline constexpr std::uint16_t no_water_body=0;
// Domain-separated SplitMix64 selector: stable per world seed and independent
// of the simulation RNG stream. The narrow provisional band is calibrated later.
inline std::uint8_t sea_level_for_seed(std::uint64_t seed) noexcept {
    std::uint64_t value=seed^0x5345414c4556454cULL;
    value=(value^(value>>30))*0xbf58476d1ce4e5b9ULL;
    value=(value^(value>>27))*0x94d049bb133111ebULL;
    value^=value>>31;
    return static_cast<std::uint8_t>(96+value%17);
}

enum class Kind : std::uint8_t { land,river,lake,ocean };
struct Cell {
    Kind kind{Kind::land};
    std::uint16_t water_body_id{};
};
static_assert(sizeof(Cell)==4,"bounded physical surface record");
struct State {
    std::array<Cell,tile_count> cells{};
    std::uint8_t sea_level{};
    std::uint16_t rules{};
};

inline bool water(Kind kind) noexcept {return kind!=Kind::land;}
inline bool land(const State& state,std::size_t tile) noexcept {
    return tile<tile_count&&state.cells[tile].kind==Kind::land;
}
inline bool water(const State& state,std::size_t tile) noexcept {
    return tile<tile_count&&water(state.cells[tile].kind);
}
bool generate(State& out,const terrain_probe::State& terrain,
              const hydrology::State& drainage,
              std::uint8_t sea_level=default_sea_level) noexcept;
bool valid(const State& state,const terrain_probe::State& terrain,
           const hydrology::State& drainage) noexcept;
inline bool coastal_land(const State& state,std::size_t tile) noexcept {
    if(!land(state,tile))return false;
    bool coast=false;
    hydrology::neighbors(tile,[&](std::size_t next){coast|=water(state,next);});
    return coast;
}
inline std::uint64_t fingerprint(const State& state) noexcept {
    std::uint64_t hash=14695981039346656037ULL;
    const auto mix=[&](std::uint8_t value) noexcept {
        hash^=value;hash*=1099511628211ULL;
    };
    mix(state.sea_level);mix(static_cast<std::uint8_t>(state.rules));
    mix(static_cast<std::uint8_t>(state.rules>>8));
    for(const auto& cell:state.cells) {
        mix(static_cast<std::uint8_t>(cell.kind));
        mix(static_cast<std::uint8_t>(cell.water_body_id));
        mix(static_cast<std::uint8_t>(cell.water_body_id>>8));
    }
    return hash;
}
}
