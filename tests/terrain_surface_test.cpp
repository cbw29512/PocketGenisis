#include "../core/terrain_surface_build.hpp"
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
using namespace genesis::terrain_surface;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}
static void synthetic(terrain_probe::State& terrain) {
    for(auto& cell:terrain.cells) {
        cell.elevation=150;cell.moisture=0;
        cell.biome=terrain_probe::classify(cell.elevation,cell.moisture);
    }
    for(unsigned x=0;x<width;++x) {
        auto& cell=terrain.cells[x];
        cell.elevation=100;cell.biome=terrain_probe::classify(cell.elevation,cell.moisture);
    }
    for(unsigned step=0;step<15;++step) {
        auto& cell=terrain.cells[20*width+10+step];
        cell.elevation=static_cast<std::uint8_t>(150-step*10);
        cell.moisture=200;cell.biome=terrain_probe::classify(cell.elevation,cell.moisture);
    }
    for(unsigned step=0;step<12;++step) {
        auto& cell=terrain.cells[40*width+40+step];
        cell.elevation=static_cast<std::uint8_t>(150-step*10);
        cell.moisture=200;cell.biome=terrain_probe::classify(cell.elevation,cell.moisture);
    }
    auto& inland=terrain.cells[40*width+70];
    inland.elevation=60;inland.biome=terrain_probe::classify(inland.elevation,inland.moisture);
}

int main() {
    try {
        terrain_probe::State terrain{};
        hydrology::State drainage{};
        synthetic(terrain);
        hydrology::generate(drainage,terrain);
        check(terrain_probe::valid(terrain)&&hydrology::valid(drainage,terrain),
              "synthetic terrain and drainage must be valid");

        auto world=std::make_unique<World>();
        world->seed=43;
        world->tiles[0].water=17; // This is ocean after sea-level classification.
        world->tiles[40*width+70].water=23; // Inland freshwater sentinel.
        check(generate(*world,terrain,drainage),"surface generation accepts valid terrain");
        check(valid(*world,terrain,drainage),"generated world surface validates");
        check(world->surface_rules==rules_id&&world->sea_level==104,
              "world stores its versioned, seeded sea level");
        check(world->tiles[0].surface==Surface::ocean,"boundary-connected low cells form ocean");
        check(coastal_land(*world,width),"land beside ocean is coastline");
        check(world->tiles[40*width+70].surface==Surface::land,
              "interior lowland is not automatically ocean");
        check(world->tiles[20*width+21].surface==Surface::river&&
              world->tiles[20*width+24].surface==Surface::lake,
              "validated drainage distinguishes river from lake");
        const auto river_body=world->tiles[20*width+21].water_body_id;
        check(river_body&&river_body==world->tiles[20*width+24].water_body_id,
              "connected river and lake share one water-body identity");
        const auto inland_lake=world->tiles[40*width+51].water_body_id;
        check(world->tiles[40*width+51].surface==Surface::lake&&inland_lake&&
              inland_lake!=river_body&&inland_lake!=world->tiles[0].water_body_id,
              "disconnected lake receives a separate water-body identity");
        check(world->tiles[40*width+70].water_body_id==no_water_body&&
              world->tiles[40*width+70].water==23&&world->tiles[0].water==0,
              "inland freshwater stock is preserved and ocean saltwater is excluded");
        world->tiles[0].water=1;
        check(!valid(*world,terrain,drainage),
              "checkpoint validation rejects freshwater inventory on an ocean tile");
        world->tiles[0].water=0;
        check(valid(*world,terrain,drainage),
              "restored ocean freshwater inventory validates");

        auto lower=std::make_unique<World>();
        lower->seed=3;
        check(generate(*lower,terrain,drainage)&&valid(*lower,terrain,drainage),
              "alternate seeded sea level validates");
        check(lower->sea_level==96&&lower->tiles[0].surface==Surface::land&&
              !coastal_land(*lower,width),
              "seeded sea-level rule controls edge-connected ocean boundary");

        const auto saved=world->tiles[0].water_body_id;
        world->tiles[0].water_body_id=99;
        check(!valid(*world,terrain,drainage),"corrupt water-body identity is rejected");
        world->tiles[0].water_body_id=saved;

        auto first=std::make_unique<World>();
        auto second=std::make_unique<World>();
        terrain_probe::State first_terrain{},second_terrain{};
        hydrology::State first_drainage{},second_drainage{};
        first->seed=second->seed=43;
        terrain_probe::generate(first_terrain,43);
        terrain_probe::generate(second_terrain,43);
        hydrology::generate(first_drainage,first_terrain);
        hydrology::generate(second_drainage,second_terrain);
        check(generate(*first,first_terrain,first_drainage)&&
              generate(*second,second_terrain,second_drainage)&&
              valid(*first,first_terrain,first_drainage)&&valid(*second,second_terrain,second_drainage),
              "seeded world surface generation and validation succeed");
        check(terrain_probe::fingerprint(first_terrain)==terrain_probe::fingerprint(second_terrain)&&
              fingerprint(*first)==fingerprint(*second),
              "same seed and rules reproduce exact persisted water topology");

        unsigned ocean_min=static_cast<unsigned>(tile_count),ocean_max=0;
        unsigned water_min=static_cast<unsigned>(tile_count),water_max=0;
        unsigned river_min=static_cast<unsigned>(tile_count),river_max=0;
        unsigned lake_min=static_cast<unsigned>(tile_count),lake_max=0;
        unsigned body_min=static_cast<unsigned>(tile_count),body_max=0;
        std::uint64_t ocean_total=0,water_total=0,river_total=0,lake_total=0,body_total=0;
        auto audit=std::make_unique<World>();
        for(std::uint64_t seed=1;seed<=32;++seed) {
            terrain_probe::State t{};
            hydrology::State d{};
            audit->seed=seed;
            terrain_probe::generate(t,seed);
            hydrology::generate(d,t);
            check(generate(*audit,t,d)&&valid(*audit,t,d),"32-seed world surface generation and validation");
            unsigned ocean=0,river=0,lake=0,bodies=0;
            for(const auto& tile:audit->tiles) {
                ocean+=tile.surface==Surface::ocean;
                river+=tile.surface==Surface::river;
                lake+=tile.surface==Surface::lake;
                bodies=std::max(bodies,unsigned(tile.water_body_id));
            }
            const unsigned water=ocean+river+lake;
            ocean_min=std::min(ocean_min,ocean);ocean_max=std::max(ocean_max,ocean);
            water_min=std::min(water_min,water);water_max=std::max(water_max,water);
            river_min=std::min(river_min,river);river_max=std::max(river_max,river);
            lake_min=std::min(lake_min,lake);lake_max=std::max(lake_max,lake);
            body_min=std::min(body_min,bodies);body_max=std::max(body_max,bodies);
            ocean_total+=ocean;water_total+=water;river_total+=river;lake_total+=lake;body_total+=bodies;
        }
        check(water_min>0&&water_max<tile_count&&river_min>0&&lake_min>0&&body_min>0,
              "seeded maps retain land, ocean, river and lake features");
        std::cout<<"SURFACE_SEEDS count=32 sea_level=96..112 ocean_min="
                 <<ocean_min<<" max="<<ocean_max<<" mean="<<(ocean_total/32)
                 <<" total_water_min="<<water_min<<" max="<<water_max<<" mean="<<(water_total/32)
                 <<" river_min="<<river_min<<" max="<<river_max<<" mean="<<(river_total/32)
                 <<" lake_min="<<lake_min<<" max="<<lake_max<<" mean="<<(lake_total/32)
                 <<" water_bodies_min="<<body_min<<" max="<<body_max<<" mean="<<(body_total/32)<<"\n";
        std::cout<<"PASS persistent world surface classification, coast, connected water bodies and deterministic sea level\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
