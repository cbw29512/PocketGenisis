#define PG_INFANT_CARE_PROBE
#define PG_AGE_NUTRITION_PROBE
#include "../core/survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){
    try{
        Citizen c{};c.id=3;c.birth_tick=1;
        for(std::uint64_t t=1;t<=24;++t)accrue_needs(c,t);
        check(c.hunger==12&&c.thirst==18,"infant fractional needs");
        c.hunger=c.thirst=0;
        for(std::uint64_t t=6*ticks_per_year+1;t<=6*ticks_per_year+24;++t)
            accrue_needs(c,t);
        check(c.hunger==18&&c.thirst==18,"school-age demand");
        c.hunger=c.thirst=0;
        for(std::uint64_t t=12*ticks_per_year+1;t<=12*ticks_per_year+24;++t)
            accrue_needs(c,t);
        check(c.hunger==24&&c.thirst==24,"adolescent baseline demand");
        c.id=1;c.hunger=c.thirst=0;
        for(std::uint64_t t=1;t<=24;++t)accrue_needs(c,t);
        check(c.hunger==24&&c.thirst==24,"founder baseline unchanged");
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=100;w->descendant_count=1;w->next_citizen_id=4;
        auto& infant=w->descendants[0];infant.id=3;infant.parent1=1;infant.parent2=2;
        infant.birth_tick=1;infant.x=w->founders[0].x;infant.y=w->founders[0].y;
        for(unsigned i=0;i<24;++i){(void)prepare_care(*w);++w->tick;}
        check(infant.hunger==12&&infant.thirst==18,"dependent accrues exactly once per tick");
        auto& stock=resource_stock(*w,infant.x,infant.y,true);stock=1;
        check(consume_resource(*w,infant,infant.x,infant.y,true)&&stock==0&&infant.thirst==6,
              "unchanged real water debit");
        check(!consume_resource(*w,infant,infant.x,infant.y,true),"no phantom water");
        std::cout<<"PASS age demand, phase stability and resource debit\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
