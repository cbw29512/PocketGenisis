#define PG_INFANT_CARE_PROBE
#include "survival.hpp"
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
        // Two siblings compete for two healthy parents. The sickest child
        // must be first, with the other parent assigned to the other child.
        w->descendant_count=3;
        auto& sibling=w->descendants[2];sibling=infant;sibling.id=5;
        infant.health=80;sibling.health=10;
        infant.thirst=80;sibling.thirst=90;
        w->founders[1].health=100;
        requests=prepare_care(*w);
        check(requests[0]==3&&requests[1]==2,"critical infant first and distinct caregiver allocation");
        // Supply trip on depleted tile: exactly one movement step with child.
        for(auto& stock:w->tiles)stock=Tile{};
        auto& parent=w->founders[0];
        parent.x=5;parent.y=6;parent.hunger=0;parent.thirst=0;
        sibling.x=5;sibling.y=6;sibling.action=Action::idle;
        w->tiles[6*width+6].water=2;
        act_survival(*w,parent,&sibling);
        check(parent.x==6&&sibling.x==6&&parent.action==Action::move&&
              sibling.action==Action::move&&w->tiles[6*width+6].water==2,"one-step dependent supply trip without free water");
        sibling.action=Action::idle;
        const auto need=sibling.thirst;
        act_survival(*w,parent,&sibling);
        check(sibling.thirst==need-12&&w->tiles[6*width+6].water==1,"actual supply consumed on arrival");
        std::cout<<"PASS temporary local infant care, critical priority, supply trips and conservation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
