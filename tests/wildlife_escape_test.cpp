#define PG_HABITAT_ECOLOGY_PROBE
#define PG_WILDLIFE_BUDGET_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_MOVEMENT_BUDGET_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_WILDLIFE_ESCAPE_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
int main(){
    try{
        auto w=std::make_unique<World>();
        auto wild=std::make_unique<Wildlife>();
        auto& a=wild->tiles[0];a.count[deer]=4;a.food_reserve[deer]=48;
        wild->tiles[2].forage_stock=100;w->tiles[2].water=100;
        Totals out{};w->tick=120;
        migrate_habitat(*w,*wild,out,AnyHabitat{},false);
        if(a.count[deer]||wild->tiles[1].count[deer]!=4||
           wild->tiles[2].count[deer]||wild->tiles[1].food_reserve[deer]!=48)
            throw std::runtime_error("wildlife must take one real step toward distant resources");
        w->tick=180;
        migrate_habitat(*w,*wild,out,AnyHabitat{},false);
        if(wild->tiles[1].count[deer]||wild->tiles[2].count[deer]!=4||
           wild->tiles[2].food_reserve[deer]!=48||out.migrated!=8||population(*wild)!=4)
            throw std::runtime_error("wildlife must reach the resource without losing reserves");
        wild->developed[1]=1;
        if(escape_step(*w,*wild,0,deer,AnyHabitat{},false)!=0)
            throw std::runtime_error("no traversal of blocked habitat");
        std::cout<<"PASS: bounded resource search, actual movement, blocked route and reserves\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
