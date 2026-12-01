#define PG_DISPOSABLE_SCALE_PROBE
#define PG_NATURAL_BALANCE_LAB_PROBE
#include "mortality.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace nb=natural_balance_mortality;
static void check(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,43);
        Citizen c{};c.id=3;c.birth_tick=1;c.lifespan_years=60;
        // Find a genuine deterministic death before the legacy lifespan.
        unsigned age=40;
        while(age<60&&nb::roll(w->seed,c.id,age)>=nb::risk(age,45))++age;
        // Use the exact policy for all ages regardless of the fixture outcome.
        for(unsigned a=1;a<=140;++a){
            w->tick=c.birth_tick+a*ticks_per_year;
            check(ExistingOldAge{}(*w,c)==nb::due(w->seed,c.id,c.birth_tick,
                w->tick,ticks_per_year,45,true),"default lab mortality selection");
            ++w->tick;
            check(!ExistingOldAge{}(*w,c),"no extra birthday roll");
            check(!ExistingOldAge{}(*w,w->founders[0]),"immortal founder");
        }
        check(age<60,"controlled early death fixture");
        w->tick=c.birth_tick+age*ticks_per_year;
        w->descendant_count=1;w->descendants[0]=c;w->next_citizen_id=4;
        update_mortality(*w);
        check(w->descendant_count==0&&w->archive_count==1&&
            w->archive[0].cause==DeathCause::old_age,"shared death archive");
        std::cout<<"PASS disposable natural balance default policy\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
