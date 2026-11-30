#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_PARTIAL_RATION_PROBE
#define PG_WILDLIFE_MOVEMENT_BUDGET_PROBE
#define PG_ROOTED_FORAGE_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
int main(){
    try{
        WildlifeTile t{};Tile r{};Totals out{};
        t.count[cattle]=2;t.count[chicken]=4;t.forage_stock=3;
        r.food=1;r.water=4;
        if(budget::movement_support(t,r,cattle,true,false)!=2)
            throw std::runtime_error("grazer movement ignores rooted forage");
        budget::pulse(t,r,out,600,0);
        if(t.forage_stock||r.food||r.water||out.forage_eaten!=3||out.food!=1||out.water!=4)
            throw std::runtime_error("separate plant stock conservation");
        if(forage::renew(t.forage_stock,5,8)!=5||t.forage_stock!=5)
            throw std::runtime_error("finite regrowth");
        std::cout<<"PASS: separate plant intake, regrowth and movement\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
