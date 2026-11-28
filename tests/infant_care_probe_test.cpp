#define PG_INFANT_CARE_PROBE
#include "care.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,44);
        w->tick=20*ticks_per_year;w->descendant_count=2;
        for(auto& f:w->founders){f.x=5;f.y=6;f.health=40;f.hunger=0;f.thirst=0;}
        auto& helper=w->descendants[0];helper.id=3;helper.birth_tick=1;
        helper.x=5;helper.y=6;helper.health=100;helper.personality[2]=80;
        auto& infant=w->descendants[1];infant.id=4;infant.parent1=1;infant.parent2=2;
        infant.birth_tick=w->tick-1;infant.x=5;infant.y=6;infant.thirst=90;infant.hunger=30;
        auto& tile=w->tiles[6*width+5];tile.water=2;tile.food=2;
        auto requests=prepare_care(*w);
        check(!requests[0]&&!requests[1]&&requests[2]==2,"living incapacitated parents permit local helper");
        check(give_care(*w,helper,&infant)&&tile.water==1&&infant.thirst==79,"actual water debit");
        check(!infant.guardian_id&&infant.parent1==1&&infant.parent2==2,"temporary care does not alter genealogy");
        check(!give_care(*w,helper,&infant)&&tile.water==1,"no double feed");
        // Missing water must not prohibit feeding if hunger is also urgent.
        infant.action=Action::idle;helper.action=Action::idle;tile.water=0;
        check(give_care(*w,helper,&infant)&&tile.food==1&&infant.hunger==19,"secondary urgent need consumes real food");
        infant.action=Action::idle;helper.action=Action::idle;tile.food=0;
        check(!give_care(*w,helper,&infant)&&infant.hunger==19,"no free relief in scarcity");
        helper.health=40;requests=prepare_care(*w);
        check(!requests[0]&&!requests[1]&&!requests[2],"no capable adult no care");
        w->founders[0].health=100;helper.health=100;
        requests=prepare_care(*w);
        check(requests[0]==2&&!requests[2],"available parent priority");
        std::cout<<"PASS temporary local infant care, parent priority and resource conservation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
