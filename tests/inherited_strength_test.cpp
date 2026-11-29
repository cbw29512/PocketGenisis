#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#include "../core/ecology.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        check(a.strength==capability::founding_score(42,1,capability::strength_domain),"founder score");
        for(auto& t:w->tiles)t={};
        a.x=b.x=50;a.y=b.y=30;w->tick=100;
        auto& tile=w->tiles[30*width+50];tile.food=30;
        a.strength=0;b.strength=100;
        check(portable::food_capacity(a)==1&&portable::food_capacity(b)==3,"bounded loads");
        Citizen neutral{};check(portable::food_capacity(neutral)==2,"neutral reference");
        check(portable::gather(*w,a)&&a.carried.food==1,"low actual debit");
        a.action=Action::idle;check(!portable::gather(*w,a),"low capacity");
        for(unsigned i=0;i<3;++i){b.action=Action::idle;check(portable::gather(*w,b),"high actual debit");}
        b.action=Action::idle;check(!portable::gather(*w,b)&&tile.food==26,"high cap and conservation");
        check(portable::valid_ledger(*w),"initial ledger");
        deliver(*w,a,b);
        const auto& born=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(born.strength==capability::inherited_score(42,3,0,100,capability::strength_domain),"birth inheritance");
        // Move outside the local resource tile, then share a real carried portion.
        a.x=b.x=49;b.action=Action::idle;
        a.action=Action::idle;a.hunger=24;
        check(portable::take(*w,a,b,false),"share carried portion");
        satisfy_need(a,false);
        check(a.hunger==12&&b.carried.food==2&&w->supplies.shared_food==1,"real shared food");
        w->tick=340;portable::expire(*w,a);portable::expire(*w,b);
        check(w->supplies.spoiled_food==3&&portable::valid_ledger(*w),"spoilage conservation");
        neutral.strength=101;check(!valid_agent(neutral),"invalid strength");
        std::cout<<"PASS inherited strength, real loads, paid sharing and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
