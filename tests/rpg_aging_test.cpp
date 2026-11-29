#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_PARENTAL_DEVELOPMENT_PROBE
#define PG_RPG_AGING_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_FATIGUE_PROBE
#include "../core/ecology.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        const auto millennium=1000*ticks_per_year;
        for(auto& f:w->founders){
            for(unsigned k=0;k<unsigned(Capability::count);++k){
                const auto kind=static_cast<Capability>(k);
                check(capability_percent(f,millennium,kind)==100&&
                      effective_score(f,84,millennium,kind)==84,"founder full capability at millennium");
            }
        }
        Citizen c{};c.id=3;c.birth_tick=1;c.strength=100;c.constitution=50;
        const auto old=1+55*ticks_per_year,ancient=1+70*ticks_per_year;
        check(effective_score(c,80,old-1,Capability::strength)==80,"adult");
        check(effective_score(c,80,old,Capability::strength)==60,"old");
        check(effective_score(c,80,ancient-1,Capability::strength)==60,"old last tick");
        check(effective_score(c,80,ancient,Capability::strength)==40,"ancient");
        check(effective_score(c,80,old,Capability::perception)==68&&
              effective_score(c,80,ancient,Capability::perception)==52,"perception");
        check(effective_score(c,80,old,Capability::intelligence)==80&&
              effective_score(c,80,ancient,Capability::intelligence)==72,"intelligence");
        check(deprivation::exposure_rate(c,old)==150&&deprivation::exposure_rate(c,ancient)==150,"age neutral constitution");
        c.x=50;c.y=30;c.parent1=1;c.parent2=2;c.lifespan_years=80;
        w->descendants[0]=c;w->descendant_count=1;w->next_citizen_id=4;
        auto& live=w->descendants[0];auto& t=w->tiles[30*width+50];
        t.food=30;t.water=0;w->tick=ancient-1;
        for(unsigned i=0;i<3;++i){live.action=Action::idle;check(portable::gather(*w,live),"paid adult stock");}
        w->tick=ancient;live.action=Action::idle;
        check(portable::food_capacity(live,w->tick)==2&&portable::valid(live),"retained above current capacity");
        check(!portable::gather(*w,live)&&live.carried.food==3&&t.food==27,"no extra gathering or deletion");
        live.hunger=24;check(portable::take(*w,live,live,false),"consume held portion");
        check(portable::valid_ledger(*w)&&live.carried.food==2,"conservation after decline");
        check(live.strength==100&&live.constitution==50,"raw unchanged");
        std::cout<<"PASS aging boundaries, immortal founders, retained supplies and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
