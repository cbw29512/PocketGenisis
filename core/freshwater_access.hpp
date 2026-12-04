#pragma once
#include "terrain_surface.hpp"

namespace genesis::freshwater_access {
// No additional inventory is introduced. The existing Tile::water stock is
// the authoritative finite freshwater debit for mapped rivers and lakes.
// Pond-like sinks currently use the existing Surface::lake classification.
// Water quality/contamination is not yet modeled; mapped freshwater is the
// current potable-source classification, and this boundary must gate future
// contamination rules before a source is considered safe.
inline constexpr std::size_t no_source=terrain_surface::tile_count;

// Return the best cardinal freshwater source reachable from this land bank.
// Highest available stock wins; row-major tile index is the deterministic tie.
inline std::size_t source_from_shore(const World& world,std::size_t shore) noexcept {
    if(world.surface_rules!=physical_surface_rules_id||
       !terrain_surface::land(world,shore)||
       world.tiles[shore].water_body_id!=terrain_surface::no_water_body)
        return no_source;

    std::size_t best=no_source;
    unsigned best_stock=0;
    hydrology::neighbors(shore,[&](std::size_t candidate) noexcept {
        const auto& source=world.tiles[candidate];
        if((source.surface!=Surface::river&&source.surface!=Surface::lake)||
           !source.water_body_id||!source.water)return;
        const auto stock=static_cast<unsigned>(source.water);
        if(stock>best_stock||(stock==best_stock&&candidate<best)) {
            best=candidate;
            best_stock=stock;
        }
    });
    return best;
}
inline bool available_from_shore(const World& world,std::size_t shore) noexcept {
    return source_from_shore(world,shore)!=no_source;
}
// One actual debit. The caller applies thirst relief only after this succeeds.
inline bool debit_from_shore(World& world,std::size_t shore) noexcept {
    const auto source=source_from_shore(world,shore);
    if(source==no_source)return false;
    --world.tiles[source].water;
    return true;
}
}
