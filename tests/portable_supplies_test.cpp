#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_INFANT_CARE_PROBE
#include "../core/survival.hpp"
#include "../core/mortality.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);w->tick=100;
        for(auto& t:w->tiles)t={};
        auto& parent=w->founders[0];parent.x=50;parent.y=30;
        auto& t=w->tiles[30*width+50];t.food=20;t.water=20;
        check(portable::gather(*w,parent)&&t.water==19&&parent.carried.water==1,"real water gathering");
        check(!portable::gather(*w,parent),"one gathering action");
        parent.action=Action::idle;
        check(portable::gather(*w,parent)&&t.food==19&&parent.carried.food==1,"real food gathering");
        const auto expiry=parent.carried.food_until;
        ++w->tick;parent.action=Action::idle;
        check(portable::gather(*w,parent)&&t.food==18&&parent.carried.food==2,"second portion");
        check(parent.carried.food_until==expiry,"no expiry reset by new food");
        parent.action=Action::idle;
        check(!portable::gather(*w,parent),"carry capacity enforced");
        parent.x=40;parent.y=30;parent.thirst=24;
        check(consume_with_reserve(*w,parent,parent,true,NoReserveFood{})&&
              parent.thirst==12&&parent.carried.water==0,"consume carried water away from source");
        w->descendant_count=1;w->next_citizen_id=4;
        auto& child=w->descendants[0];child.id=3;child.parent1=1;child.parent2=2;
        child.birth_tick=1;child.x=parent.x;child.y=parent.y;child.hunger=24;
        parent.hunger=parent.thirst=0;parent.action=Action::idle;
        check(give_care(*w,parent,&child)&&child.hunger==12&&parent.carried.food==1,
              "dependent uses actual carried food");
        check(w->supplies.shared_food==1&&portable::valid_ledger(*w),"shared debit reconciles");
        w->tick=expiry;parent.action=Action::idle;portable::expire(*w,parent);
        check(parent.carried.food==0&&w->supplies.spoiled_food==1,"expired food is not edible");
        check(portable::valid_ledger(*w),"spoiled stock reconciles");
        child.birth_tick=1;w->tick=20*ticks_per_year+1;
        child.x=50;child.y=30;child.action=Action::idle;child.hunger=child.thirst=0;
        check(portable::gather(*w,child),"adult can collect water");
        child.health=0;archive_death(*w,child,DeathCause::dehydration);
        w->descendant_count=0;child=Citizen{};
        check(portable::holdings(*w).dead_water==1&&portable::valid_ledger(*w),
              "death inventory retained as inaccessible loss");
        ++w->supplies.gathered_water;
        check(!portable::valid_ledger(*w),"unaccounted stock rejected");
        std::cout<<"PASS portable supply debit, carrying, sharing, spoilage and death accounting\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
