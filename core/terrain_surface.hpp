#pragma once
#include "terrain_probe.hpp"
#include "hydrology.hpp"
#include <cstdint>

#ifndef PG_PHYSICAL_SURFACE_PROBE
#error "Include integrated_profile.hpp before using physical surface state"
#endif

namespace genesis::terrain_surface {
inline constexpr std::size_t tile_count=std::size_t(width)*height;
inline constexpr std::uint16_t rules_id=physical_surface_rules_id;
inline constexpr std::uint16_t no_water_body=0;
inline constexpr std::uint8_t min_sea_level=96,max_sea_level=112;
inline constexpr std::uint8_t default_sea_level=(min_sea_level+max_sea_level)/2;
inline constexpr std::uint64_t seed_domain=0x5345414c4556454cULL;

// Domain-separated SplitMix64: stable per world seed, independent of simulation RNG.
inline std::uint8_t sea_level_for_seed(std::uint64_t seed) noexcept {
    std::uint64_t value=seed^seed_domain;
    value=(value^(value>>30))*0xbf58476d1ce4e5b9ULL;
    value=(value^(value>>27))*0x94d049bb133111ebULL;
    value^=value>>31;
    return static_cast<std::uint8_t>(min_sea_level+
        value%(std::uint64_t(max_sea_level)-min_sea_level+1));
}
inline bool water(Surface surface) noexcept {return surface!=Surface::land;}
inline bool land(const World& world,std::size_t tile) noexcept {
    return tile<tile_count&&world.tiles[tile].surface==Surface::land;
}
inline bool water(const World& world,std::size_t tile) noexcept {
    return tile<tile_count&&water(world.tiles[tile].surface);
}
bool generate(World& world,const terrain_probe::State& terrain,
              const hydrology::State& drainage) noexcept;
bool valid(const World& world,const terrain_probe::State& terrain,
           const hydrology::State& drainage) noexcept;
inline bool coastal_land(const World& world,std::size_t tile) noexcept {
    if(!land(world,tile))return false;
    bool coast=false;
    hydrology::neighbors(tile,[&](std::size_t next){coast|=water(world,next);});
    return coast;
}
inline std::uint64_t fingerprint(const World& world) noexcept {
    std::uint64_t hash=14695981039346656037ULL;
    const auto mix=[&](std::uint8_t value) noexcept {
        hash^=value;hash*=1099511628211ULL;
    };
    for(unsigned shift=0;shift<64;shift+=8)mix(static_cast<std::uint8_t>(world.seed>>shift));
    mix(world.sea_level);
    mix(static_cast<std::uint8_t>(world.surface_rules));
    mix(static_cast<std::uint8_t>(world.surface_rules>>8));
    for(const auto& tile:world.tiles) {
        mix(static_cast<std::uint8_t>(tile.surface));
        mix(static_cast<std::uint8_t>(tile.water_body_id));
        mix(static_cast<std::uint8_t>(tile.water_body_id>>8));
    }
    return hash;
}
}
