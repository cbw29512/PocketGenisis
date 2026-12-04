#include "../core/terrain_surface_build.hpp"
#include <algorithm>
#include <iostream>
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
        cell.elevation=70;cell.biome=terrain_probe::classify(cell.elevation,cell.moisture);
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

        State surface{};
        check(generate(surface,terrain,drainage,80),"surface generation accepts valid terrain");
        check(valid(surface,terrain,drainage),"generated surface validates");
        check(surface.cells[0].kind==Kind::ocean,"boundary-connected low cells form ocean");
        check(coastal_land(surface,width),"land beside ocean is coastline");
        check(surface.cells[40*width+70].kind==Kind::land,
              "interior lowland is not automatically ocean");
        check(surface.cells[20*width+21].kind==Kind::river&&
              surface.cells[20*width+24].kind==Kind::lake,
              "validated drainage distinguishes river from lake");
        const auto river_body=surface.cells[20*width+21].water_body_id;
        check(river_body&&river_body==surface.cells[20*width+24].water_body_id,
              "connected river and lake share one water-body identity");
        const auto inland_lake=surface.cells[40*width+51].water_body_id;
        check(surface.cells[40*width+51].kind==Kind::lake&&inland_lake&&
              inland_lake!=river_body&&inland_lake!=surface.cells[0].water_body_id,
              "disconnected lake receives a separate water-body identity");
        check(surface.cells[40*width+70].water_body_id==no_water_body,
              "land uses the explicit no-water-body sentinel");

        State lower_sea{};
        check(generate(lower_sea,terrain,drainage,69),"alternate sea level remains deterministic");
        check(lower_sea.cells[0].kind==Kind::land&&!coastal_land(lower_sea,width),
              "sea-level parameter controls the edge-connected ocean boundary");

        auto corrupted=surface;
        corrupted.cells[0].water_body_id=99;
        check(!valid(corrupted,terrain,drainage),"invalid connected water-body ID is rejected");

        terrain_probe::State first_terrain{},second_terrain{};
        hydrology::State first_drainage{},second_drainage{};
        State first_surface{},second_surface{};
        terrain_probe::generate(first_terrain,43);
        terrain_probe::generate(second_terrain,43);
        hydrology::generate(first_drainage,first_terrain);
        hydrology::generate(second_drainage,second_terrain);
        check(generate_seeded(first_surface,first_terrain,first_drainage,43)&&
              generate_seeded(second_surface,second_terrain,second_drainage,43),
              "seeded terrain surface generation succeeds");
        check(first_surface.sea_level==sea_level_for_seed(43)&&
              first_surface.sea_level>=96&&first_surface.sea_level<=112,
              "sea level is a deterministic, bounded function of world seed");
        check(terrain_probe::fingerprint(first_terrain)==terrain_probe::fingerprint(second_terrain)&&
              fingerprint(first_surface)==fingerprint(second_surface),
              "same seed and rules reproduce exact terrain and water topology");

        unsigned ocean_min=static_cast<unsigned>(tile_count),ocean_max=0;
        unsigned water_min=static_cast<unsigned>(tile_count),water_max=0;
        unsigned river_min=static_cast<unsigned>(tile_count),river_max=0;
        unsigned lake_min=static_cast<unsigned>(tile_count),lake_max=0;
        unsigned body_min=static_cast<unsigned>(tile_count),body_max=0;
        std::uint64_t ocean_total=0,water_total=0,river_total=0,lake_total=0,body_total=0;
        for(std::uint64_t seed=1;seed<=32;++seed) {
            terrain_probe::State t{};
            hydrology::State d{};
            State s{};
            terrain_probe::generate(t,seed);
            hydrology::generate(d,t);
            check(generate_seeded(s,t,d,seed)&&valid(s,t,d),
                  "32-seed surface generation and validation");
            unsigned ocean=0,river=0,lake=0,bodies=0;
            for(const auto& cell:s.cells) {
                ocean+=cell.kind==Kind::ocean;
                river+=cell.kind==Kind::river;
                lake+=cell.kind==Kind::lake;
                bodies=std::max(bodies,unsigned(cell.water_body_id));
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
        std::cout<<"PASS physical surface classification, coast, connected water bodies and deterministic sea level\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
