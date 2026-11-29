#pragma once
#include "terrain_probe.hpp"
#include "wildlife_breeding.hpp"

namespace genesis::wildlife {
struct AnyHabitat {
    constexpr bool operator()(std::size_t,std::size_t) const noexcept {return true;}
};
// Provisional habitat eligibility (not an exact natural species range).
// Lowland, grassland, forest, dryland, highland; stable existing biome IDs.
// No new map-sized state: the view borrows the authoritative terrain.
struct TerrainHabitat {
    const terrain_probe::State& terrain;
    bool operator()(std::size_t tile,std::size_t species) const noexcept {
        constexpr std::array<unsigned,species_count> masks{{
            0b10111, // deer: lowland, plains, forest, highland
            0b11111, // rabbit: broad terrestrial range
            0b00111, // boar: lowland, plains, forest
            0b00011, // cattle: lowland, plains
            0b00111, // chicken: lowland, plains, forest
            0b11111, // wolf: broad terrestrial range
            0b10101, // bear: lowland, forest, highland
        }};
        const auto b=static_cast<unsigned>(terrain.cells[tile].biome);
        return species<species_count&&b<5&&(masks[species]&(1u<<b));
    }
};
}
