#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_PREY_SWITCH_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        WildlifeTile t{};Totals out{};
        t.count[deer]=1;t.count[rabbit]=40;
        check(budget::prey_food(t,4,out,0)==4,"actual food yield");
        check(t.count[deer]==1&&t.count[rabbit]==38&&out.predation==2&&out.deaths==2,
              "abundant prey selected rather than rare first-listed species");
        t.count[rabbit]=0;
        check(budget::prey_food(t,4,out,0)==4&&!t.count[deer]&&out.deaths==3,
              "rare prey not artificially protected");
        check(!budget::prey_food(t,4,out,0)&&out.deaths==3,"no food from extinct prey");
        std::cout<<"PASS: abundance response, actual kills, extinction\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
