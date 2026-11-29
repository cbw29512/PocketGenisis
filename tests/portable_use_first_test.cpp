#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_PORTABLE_USE_FIRST_PROBE
#define PG_AGE_NUTRITION_PROBE
#define PG_DAILY_SUBSISTENCE_PROBE
#include "survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& c=w->founders[0];
        auto& t=w->tiles[std::size_t(c.y)*width+c.x];
        t.food=t.water=2000;
        // Keep the test stationary and isolate the actual paid transactions
        // from migration, fatigue and work. Natural needs still accrue.
        unsigned meals=0,drinks=0;
        for(w->tick=0;w->tick<ticks_per_year;++w->tick){
            accrue_needs(c,w->tick);portable::expire(*w,c);
            if(c.hunger>=12){
                check(consume_with_reserve(*w,c,c,false,NoReserveFood{}),"meal");
                ++meals;
            }else if(c.thirst>=12){
                check(consume_with_reserve(*w,c,c,true,NoReserveFood{}),"drink");
                ++drinks;
            }else portable::gather(*w,c);
        }
        check(meals>=1094&&drinks>=1094,"daily requirements met");
        check(w->supplies.consumed_food>1000,"carried meals consumed despite local abundance");
        check(!w->supplies.spoiled_food,"no routine spoilage in abundant stationary environment");
        check(portable::valid_ledger(*w),"portable ledger reconciles");
        check(t.food+w->supplies.gathered_food+(meals-w->supplies.consumed_food)==2000,
              "all food debits reconcile");
        c.action=Action::idle;c.hunger=0;
        c.carried.water=1;
        check(!portable::gather(*w,c),"no idle food hoarding");
        std::cout<<"PASS: one-year supply use, collection restraint and conservation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
