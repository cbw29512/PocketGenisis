#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_PARTIAL_RATION_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_WILDLIFE_CAUSE_EVIDENCE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        WildlifeTile a{},b{};Tile r{};Totals out{};
        a.count[deer]=4;a.food_reserve[deer]=48;a.water_reserve[deer]=16;
        condition::move(a,b,deer,2);
        check(a.count[deer]==2&&b.count[deer]==2&&
              a.food_reserve[deer]==24&&b.food_reserve[deer]==24&&
              a.water_reserve[deer]==8&&b.water_reserve[deer]==8,"migration reserve conservation");
        budget::pulse(b,r,out,600,0);
        check(b.count[deer]==2&&b.food_reserve[deer]==16&&
              !b.water_reserve[deer]&&!out.deaths,"one missed feeding uses reserves");
        condition::remove(a,deer,2);
        check(!a.count[deer]&&!a.food_reserve[deer]&&!a.water_reserve[deer],"extinction clears reserves");
        std::uint16_t energy=0;
        check(condition::balance(energy,3,4,3)==0&&energy==8,"actual excess refills reserve");
        check(condition::balance(energy,0,4,3)==0&&energy==4,"reserve spent");
        check(condition::balance(energy,0,4,3)==0&&energy==0,"reserve exhausted");
        check(condition::balance(energy,0,4,3)==4&&energy==0,"real shortage remains possible");
        std::cout<<"PASS: cohort reserves, migration, depletion and removal\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
