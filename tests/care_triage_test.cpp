#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#include "../core/survival.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t={};
        w->tick=100;
        auto& parent=w->founders[0];parent.x=50;parent.y=30;
        parent.hunger=13;parent.thirst=13;
        w->founders[1].health=10;
        auto& infant=w->descendants[0];infant.id=3;infant.parent1=1;infant.parent2=2;
        infant.birth_tick=1;infant.x=50;infant.y=30;infant.thirst=80;infant.hunger=80;
        w->descendant_count=1;w->next_citizen_id=4;
        auto& tile=w->tiles[30*width+50];tile.water=2;
        auto requests=prepare_care(*w);
        check(requests[0]==1,"moderately thirsty parent assigned critical dependent");
        act_survival(*w,parent,&infant);
        check(parent.action==Action::care&&infant.thirst==69&&tile.water==1,"one actual care debit");
        check(parent.thirst==14,"parent pays own need accrual and no free relief");
        parent.thirst=23;infant.thirst=80;infant.action=Action::idle;
        act_survival(*w,parent,&infant);
        check(parent.action==Action::drink&&parent.thirst==12&&tile.water==0,"unsafe deferral refused");
        parent.hunger=13;parent.thirst=13;infant.hunger=13;infant.thirst=13;
        check(!care_window(parent,infant),"ordinary infant need does not override personal urgency");
        parent.health=49;infant.thirst=100;
        check(!care_window(parent,infant),"weak caregiver cannot defer");
        parent.health=100;infant.action=Action::idle;
        check(!give_care(*w,parent,&infant),"empty stock cannot satisfy care");
        std::cout<<"PASS emergency infant care triage and actual consumption\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
