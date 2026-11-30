#define PG_WILDLIFE_BREEDING_PROBE
#define PG_WILDLIFE_TOLERANCE_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        WildlifeTile tile{};Tile resources{};Totals totals{};
        tile.count[rabbit]=8;
        pulse_species(tile,resources,false,false,totals,600,0);
        check(tile.count[rabbit]==7&&totals.deaths==1&&
              !totals.food&&!totals.water,"shortage does not immediately kill entire group");
        tile={};resources={};totals={};
        tile.count[rabbit]=4;resources.food=resources.water=3;
        pulse_species(tile,resources,false,false,totals,3600,0);
        check(tile.count[rabbit]==4&&!totals.births&&totals.food==3&&totals.water==3,
              "unfed group cannot reproduce; no free resources");
        tile={};resources={};totals={};
        tile.count[rabbit]=1;
        for(std::uint64_t tick=600;tick<=4800;tick+=600)
            pulse_species(tile,resources,false,false,totals,tick,0);
        check(!tile.count[rabbit]&&totals.deaths==1,"persistent shortage can kill a singleton");
        resources.food=resources.water=100;
        pulse_species(tile,resources,true,true,totals,7200,0);
        check(!tile.count[rabbit]&&!totals.births,"no spontaneous recovery after extinction");
        tile.count[rabbit]=4;
        pulse_species(tile,resources,false,false,totals,10800,0);
        check(tile.count[rabbit]==7&&totals.births==3&&resources.food==93&&
              resources.water==93,"fully fed surviving group can reproduce");
        std::cout<<"PASS: bounded shortage mortality, resource accounting, recruitment and extinction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
