#pragma once
#include "observer_map.hpp"

namespace genesis::observer {
// Selection is a coordinate, not a new simulated entity or stored copy.
inline constexpr std::size_t no_terrain=std::size_t(width)*height;
inline constexpr std::size_t terrain_at(int x,int y) noexcept {
    return x<0||y<0||x>=int(width*tile_px)||y>=int(height*tile_px)
        ?no_terrain:std::size_t(y/tile_px)*width+std::size_t(x/tile_px);
}
inline const char* biome_name(terrain_probe::Biome b) noexcept {
    switch(b){
        case terrain_probe::Biome::lowland:return "Lowland";
        case terrain_probe::Biome::grassland:return "Grassland / plain";
        case terrain_probe::Biome::forest:return "Forest";
        case terrain_probe::Biome::dryland:return "Dryland";
        case terrain_probe::Biome::highland:return "Highland";
    }
    return "Unknown";
}
struct TerrainStats {
    bool valid{},wet{},lake{},mineral_discovered{};
    terrain_probe::Biome biome{};
    unsigned x{},y{},elevation{},moisture{},food{},water{},wood{},stone{};
    unsigned catchment{},runoff{},fish{},aquatic_forage{},meat{};
    std::array<unsigned,wildlife::species_count> animals{};
    unsigned pixels{},buildings{},building_projects{},mineral_remaining{};
    terrain_resources::Mineral mineral{};
};
inline TerrainStats inspect_terrain(const integrated::State& s,std::size_t i) noexcept {
    TerrainStats out{};
    if(i>=s.world.tiles.size())return out;
    out.valid=true;out.x=i%width;out.y=i/width;
    const auto& t=s.terrain.cells[i];const auto& stock=s.world.tiles[i];
    const auto& d=s.drainage.cells[i];const auto& a=s.wild.tiles[i];
    out.biome=t.biome;out.elevation=t.elevation;out.moisture=t.moisture;
    out.food=stock.food;out.water=stock.water;out.wood=stock.wood;out.stone=stock.stone;
    out.wet=hydrology::wet(d);out.lake=hydrology::lake(d);
    out.catchment=d.area;out.runoff=d.runoff;
    out.fish=s.fish.cells[i].fish;out.aquatic_forage=s.fish.cells[i].forage;
    out.meat=a.meat;
    for(unsigned k=0;k<out.animals.size();++k)out.animals[k]=a.count[k];
    const auto& mineral=s.minerals.deposits[i];
    // Never reveal undiscovered mineral identity or stock.
    if(mineral.discovered){
        out.mineral_discovered=true;out.mineral=mineral.kind;out.mineral_remaining=mineral.remaining;
    }
    const auto count=[&](const Citizen& c){if(c.x==out.x&&c.y==out.y)++out.pixels;};
    for(const auto& c:s.world.founders)count(c);
    for(std::size_t j=0;j<s.world.descendant_count;++j)count(s.world.descendants[j]);
    for(const auto& site:s.sites.sites)if(site.tile==i){
        out.buildings+=site.stage==construction::Stage::complete;
        out.building_projects+=site.stage==construction::Stage::building;
    }
    return out;
}
}
