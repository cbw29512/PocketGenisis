#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_MOVEMENT_BUDGET_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        WildlifeTile t{};Tile r{};
        r.food=4;r.water=4;
        check(budget::movement_support(t,r,rabbit,false,false)==16,"rabbit demand");
        check(budget::movement_support(t,r,cattle,false,false)==2,"cattle demand");
        t.count[deer]=4;
        check(!budget::movement_support(t,r,rabbit,false,false),"resident competition");
        check(budget::movement_support(t,r,deer,true,false)==4,"origin excludes own group");
        r.water=8;
        check(budget::movement_support(t,r,wolf,false,false)==4,"prey yield and shared water");
        t.count[wolf]=4;
        check(!budget::movement_support(t,r,wolf,false,false),"predator water competition");
        std::cout<<"PASS: migration uses shared resource units\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
