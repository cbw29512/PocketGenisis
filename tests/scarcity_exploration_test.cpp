#define PG_INFANT_CARE_PROBE
#define PG_SCARCITY_EXPLORATION_PROBE
#include "../core/survival.hpp"
#include <iostream>
#include <stdexcept>
#include <memory>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t={};
        w->tick=20*ticks_per_year;
        Citizen adult{};adult.id=3;adult.birth_tick=1;adult.x=50;adult.y=30;
        adult.hunger=80;adult.thirst=80;
        const auto initial=adult;
        const auto streams=w->streams;
        act_survival(*w,adult);
        check(adult.action==Action::move&&distance_between(adult,initial)==1,"stranded mortal explores");
        check(adult.hunger==81&&adult.thirst==81&&adult.health==100,"no free need relief");
        for(unsigned i=0;i<streams.size();++i)
            check(streams[i].state==w->streams[i].state,"no ordinary RNG draw");
        adult.x=0;adult.y=0;
        act_survival(*w,adult);
        check(adult.x<width&&adult.y<height&&adult.x+adult.y==1,"map edge valid");
        adult.x=50;adult.y=30;adult.hunger=0;adult.thirst=0;
        Citizen infant{};infant.id=4;infant.birth_tick=w->tick-1;
        infant.x=adult.x;infant.y=adult.y;infant.hunger=80;infant.thirst=80;
        const auto original=adult;
        act_survival(*w,adult,&infant);
        check(adult.action==Action::move&&infant.action==Action::move,"caregiver searches with infant");
        check(distance_between(adult,original)==1&&distance_between(adult,infant)==0,"one local transport step");
        check(infant.hunger==80&&infant.thirst==80,"transport does not create supplies");
        auto& tile=w->tiles[std::size_t(adult.y)*width+adult.x];tile.water=1;
        infant.action=Action::idle;
        act_survival(*w,adult,&infant);
        check(tile.water==0&&infant.thirst==68&&adult.action==Action::care,"actual local care precedes migration");
        std::cout<<"PASS local scarcity exploration and infant transport\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
