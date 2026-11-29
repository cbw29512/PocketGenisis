#define PG_WILDLIFE_BREEDING_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        unsigned rabbits=0,deer_opportunities=0,bears=0;
        for(std::uint64_t t=600;t<=86400;t+=600){
            rabbits+=breeding_due(rabbit,t,0);
            deer_opportunities+=breeding_due(deer,t,0);
            bears+=breeding_due(bear,t,0);
        }
        check(rabbits==24&&deer_opportunities==2&&bears==1,"distinct breeding opportunities");
        check(breeding_due(rabbit,3000,1)&&!breeding_due(rabbit,3000,0),"local phases");
        WildlifeTile group{};Tile stock{};Totals out{};
        group.count[rabbit]=4;group.count[deer]=4;
        stock.food=100;stock.water=100;
        pulse_species(group,stock,false,false,out,3600,0);
        check(group.count[rabbit]==7&&group.count[deer]==4&&out.births==3,
              "actual distinct reproduction");
        check(stock.food==89&&stock.water==89,"births consume actual stocks");
        check(candidate_offspring(1,64,rabbit)==0&&candidate_offspring(64,64,rabbit)==0,
              "no singleton reproduction or capacity overflow");
        group={};out={};stock={};group.count[rabbit]=4;stock.food=4;stock.water=4;
        pulse_species(group,stock,false,false,out,3600,0);
        check(group.count[rabbit]==4&&!out.births,"no extra resources, no births");
        pulse_species(group,stock,false,false,out,7200,0);
        check(!group.count[rabbit]&&out.deaths==4,"starvation still possible");
        stock.food=100;stock.water=100;
        pulse_species(group,stock,true,true,out,10800,0);
        check(!group.count[rabbit]&&!out.births,"no extinct population respawn");
        std::cout<<"PASS: distinct animal breeding, conserved resources and extinction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
