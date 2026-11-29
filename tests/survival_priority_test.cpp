#define PG_SURVIVAL_PRIORITY_PROBE
#define PG_INFANT_CARE_PROBE
#include "survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::priority;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        check(primary({true,true,true,true})==Need::air_safety,"immediate danger");
        check(primary({false,true,true,true})==Need::exposure,"dangerous exposure");
        check(primary({false,false,true,true})==Need::water,"hydration before food");
        check(primary({false,false,false,true})==Need::food,"safe hydration");
        check(primary({})==Need::none,"no artificial emergency");
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& tile:w->tiles)tile={};
        auto& c=w->founders[0];c.x=10;c.y=10;
        auto& t=w->tiles[10*width+10];t.food=8;t.water=8;
        c.hunger=70;c.thirst=12;
        act_survival(*w,c);
        check(c.action==Action::drink&&t.water==7&&t.food==8,"one real prioritized drink");
        c.hunger=70;c.thirst=0;
        act_survival(*w,c);
        check(c.action==Action::eat&&t.food==7&&t.water==7,"food when hydrated");
        t.water=0;c.hunger=70;c.thirst=30;
        act_survival(*w,c);
        check(c.action==Action::eat&&t.food==6,"unavailable water permits useful food fallback");
        Citizen child{};child.id=3;child.parent1=1;child.parent2=2;
        child.x=c.x;child.y=c.y;child.hunger=80;child.thirst=12;
        c.hunger=c.thirst=0;c.action=Action::idle;t.water=5;
        check(give_care(*w,c,&child)&&child.action==Action::drink&&t.water==4&&t.food==6,
              "care shares hydration priority");
        auto& patient=w->founders[1];patient.x=c.x;patient.y=c.y;
        patient.health=10;patient.hunger=80;patient.thirst=12;patient.action=Action::idle;
        c.action=Action::idle;
        check(assist_founder(*w,c,patient)&&patient.action==Action::drink&&t.water==3,
              "founder assistance shares hydration priority");
        std::cout<<"PASS: hazard ordering, actual self/care debits and fallback\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
