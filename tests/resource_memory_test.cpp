#define PG_RESOURCE_MEMORY_PROBE
#define PG_SCARCITY_EXPLORATION_PROBE
#include "../core/survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t={};
        Citizen c{};c.id=3;c.birth_tick=1;c.x=10;c.y=10;
        w->tick=20*ticks_per_year;
        const auto origin=10*width+10;
        w->tiles[origin].water=20;
        resource_memory::observe(*w,c);
        check(c.remembered.water==origin+1&&!c.remembered.food,"only observed water remembered");
        c.x=30;c.y=10;c.thirst=5;
        act_survival(*w,c);
        check(c.x==29&&c.action==Action::move&&c.thirst==6,"anticipatory return to known source");
        // A remote stock change is not visible until the traveler arrives.
        w->tiles[origin].water=0;
        c.thirst=80;act_survival(*w,c);
        check(c.x==28&&c.remembered.water==origin+1,"no distant knowledge of depletion");
        c.x=10;c.y=10;resource_memory::observe(*w,c);
        check(!c.remembered.water,"observed depletion invalidates memory");
        c.x=0;c.y=0;w->tiles[0].food=12;resource_memory::observe(*w,c);
        check(c.remembered.food==1,"tile zero has valid distinct encoding");
        c.remembered.food=width*height+1;
        check(!valid_agent(c),"out-of-bounds memory rejected");
        Citizen newborn{};
        check(!newborn.remembered.food&&!newborn.remembered.water,"no inherited memories");
        std::cout<<"PASS observed source memory, proactive travel and local invalidation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
