#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#define PG_FAMILY_PROVISIONING_PROBE
#include "../core/survival.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t={};
        w->tick=2*ticks_per_year+1;
        auto& a=w->founders[0];auto& b=w->founders[1];
        a.x=b.x=50;a.y=b.y=30;b.health=10;
        auto& c=w->descendants[0];
        c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;
        c.x=a.x;c.y=a.y;c.hunger=80;
        w->descendant_count=1;w->next_citizen_id=4;
        check(life_stage(c,w->tick)==LifeStage::child,"mobile child");
        auto& stock=w->tiles[30*width+50];stock.food=2;
        check(step_survival(*w),"authoritative step");
        check(a.action==Action::care&&c.action==Action::eat,"actual family meal");
        check(stock.food==1&&c.hunger==69&&c.thirst==1,"one paid portion, one accrual, no second action");
        check(a.hunger==1&&a.thirst==1,"adult still pays own needs");
        c.hunger=10;c.thirst=0;c.action=Action::eat;
        const auto mild=prepare_care(*w);
        check(!mild[0]&&!mild[1]&&c.hunger==11&&c.action==Action::idle,"mild child retains independence");
        c.hunger=80;c.thirst=0;a.health=49;
        const auto unsafe=prepare_care(*w);
        check(!unsafe[0]&&!unsafe[1],"unsafe caregivers not assigned");
        a.health=100;stock.food=0;
        check(!give_care(*w,a,&c)&&c.hunger==81,"no free food");
        // An unhelped child still gets a normal action, but no second accrual.
        stock.food=1;
        act_survival_with_work(*w,c,nullptr,NoDiscretionaryWork{},NoReserveFood{},true);
        check(c.action==Action::eat&&stock.food==0&&c.hunger==69,"unhelped child independently eats");
        std::cout<<"PASS family care, paid food, independent child and one action per tick\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
