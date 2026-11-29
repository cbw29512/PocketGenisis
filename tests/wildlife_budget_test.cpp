#define PG_WILDLIFE_BUDGET_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        budget::Shares need{{4,4,4,4,4,0,0}};
        for(unsigned p=0;p<7;++p){
            const auto a=budget::allocate(need,13,p);
            unsigned sum=0;
            for(unsigned k=0;k<7;++k){check(a[k]<=need[k],"oversupply");sum+=a[k];}
            check(sum==13,"exact allocation");
        }
        WildlifeTile tile{};Tile stock{};Totals totals{};
        tile.count[deer]=4;tile.count[rabbit]=4;stock.food=stock.water=5;
        pulse_species(tile,stock,false,false,totals,600,0);
        check(tile.count[deer]==4&&tile.count[rabbit]==4&&!totals.deaths&&
              !stock.food&&!stock.water&&totals.food==5&&totals.water==5,
              "different species demands use actual stocks");
        tile={};stock={};totals={};
        tile.count[deer]=4;tile.count[wolf]=2;stock.food=4;stock.water=6;
        pulse_species(tile,stock,false,false,totals,600,0);
        check(tile.count[deer]==3&&tile.count[wolf]==2&&totals.predation==1&&
              totals.deaths==1&&totals.food==4&&totals.water==6,
              "one actual prey can feed multiple predators");
        tile={};stock={};totals={};tile.count[rabbit]=4;stock.food=stock.water=10;
        pulse_species(tile,stock,false,false,totals,3600,0);
        check(tile.count[rabbit]==7&&totals.births==3&&stock.food==8&&stock.water==8,
              "resource-paid bloom remains possible");
        tile={};stock={};totals={};tile.count[rabbit]=8;
        pulse_species(tile,stock,false,false,totals,600,0);
        check(tile.count[rabbit]==7&&totals.deaths==1&&!totals.births,
              "shortage mortality without free recruitment");
        std::cout<<"PASS: resource allocation, prey yield, births and mortality\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
