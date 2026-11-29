#define PG_HABITAT_ECOLOGY_PROBE
#include "freshwater.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;

static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

int main(){
    try{
        auto w=std::make_unique<World>();
        auto wild=std::make_unique<Wildlife>();
        auto terrain=std::make_unique<terrain_probe::State>();
        using B=terrain_probe::Biome;
        for(auto& c:terrain->cells)c.biome=B::dryland;
        const std::size_t origin=width+1,dest=origin+1,blocked=origin-1;
        terrain->cells[origin].biome=B::grassland;
        terrain->cells[dest].biome=B::grassland;
        w->tiles[origin].food=w->tiles[origin].water=100;
        w->tiles[dest].food=w->tiles[dest].water=100;
        w->tiles[blocked].food=w->tiles[blocked].water=100;
        const TerrainHabitat habitat{*terrain};
        check(habitat(origin,deer)&&!habitat(blocked,deer)&&habitat(blocked,rabbit),
              "species-specific habitat eligibility");
        wild->tiles[origin].count[deer]=4;
        Totals totals{};w->tick=600;
        migrate_habitat(*w,*wild,totals,habitat,true);
        check(wild->tiles[origin].count[deer]==2&&wild->tiles[dest].count[deer]==2&&
              !wild->tiles[blocked].count[deer]&&population(*wild)==4&&totals.migrated==2,
              "actual breeding pair transfer, preserve source, reject unsuitable destination");
        wild->tiles[origin].count[deer]=1;wild->tiles[dest].count[deer]=1;
        totals={};w->tick=720;
        migrate_habitat(*w,*wild,totals,habitat,true);
        check(!wild->tiles[origin].count[deer]&&wild->tiles[dest].count[deer]==2&&
              totals.migrated==1&&population(*wild)==2,"isolated individuals reconnect");
        wild->tiles[dest].count[deer]=0;
        w->tick=1200;
        advance(*w,*wild,totals,predator_candidate,false,habitat);
        check(!population(*wild)&&!totals.births,"global extinction cannot resurrect");
        wild->tiles[blocked].count[deer]=2;
        w->tick=1260;
        migrate_habitat(*w,*wild,totals,habitat,true);
        check(!wild->tiles[blocked].count[deer]&&wild->tiles[origin].count[deer]==2,
              "incompatible origin evacuates into real habitat");
        check(valid(*wild),"valid aggregate wildlife");
        auto fish=std::make_unique<freshwater::State>();
        auto river=std::make_unique<hydrology::State>();
        river->cells[origin].runoff=12;
        river->cells[origin].downstream=dest;
        river->cells[dest].runoff=12;
        fish->cells[origin]={1,1,16};fish->cells[dest]={1,1,16};
        fish->initial=2;fish->forage_initial=32;
        w->tick=1200;
        freshwater::migrate(*w,*fish,false,river.get());
        check(!fish->cells[origin].fish&&fish->cells[dest].fish==2&&
              freshwater::valid(*fish),"connected fish singleton reunion");
        fish->cells[dest].fish=4;fish->initial=4;
        w->tick=4200; // odd parity, previously no recolonization opportunity
        freshwater::migrate(*w,*fish,false,river.get());
        check(fish->cells[origin].fish==2&&fish->cells[dest].fish==2&&
              freshwater::valid(*fish),"odd-parity freshwater recolonization");
        river->cells[origin].downstream=hydrology::none;
        fish->cells[origin].fish=4;fish->cells[dest].fish=0;
        w->tick=7200;
        freshwater::migrate(*w,*fish,false,river.get());
        check(!fish->cells[dest].fish&&freshwater::valid(*fish),
              "no fish transfer across disconnected water");

        std::cout<<"PASS: habitat eligibility, local recolonization, reunion, conservation, extinction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
