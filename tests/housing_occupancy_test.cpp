#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#include "../storage/integrated_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create");
        auto s=std::make_unique<integrated::State>(sim->state());
        auto& w=s->world;auto& homes=s->residences;
        w.tick=20*ticks_per_year+41;s->cadence=60;s->laws=world_step::persistable_laws(s->cadence);
        auto& a=w.founders[0];auto& b=w.founders[1];
        const auto k=unsigned(construction::hut);
        const auto tile=construction::location(a);
        s->sites.sites[k]={construction::Stage::complete,tile,0,40,w.tick-40,w.tick,w.tick};
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"complete hut");
        w.descendant_count=1;w.next_citizen_id=4;
        auto& child=w.descendants[0];child.id=3;child.parent1=1;child.parent2=2;
        child.birth_tick=w.tick-1;child.x=a.x;child.y=a.y;
        check(!housing::admit(w,s->sites,s->shelter_conditions,homes,k,child),"no independent infant claim");
        check(housing::admit(w,s->sites,s->shelter_conditions,homes,k,a),"adult takes local bed");
        check(!housing::admit(w,s->sites,s->shelter_conditions,homes,k,a),"no duplicate residence");
        check(housing::admit(w,s->sites,s->shelter_conditions,homes,k,child),"local dependent joins parent");
        b.x=a.x;b.y=a.y;
        check(!housing::admit(w,s->sites,s->shelter_conditions,homes,k,b),"capacity enforced");
        check(housing::occupied(homes,k)==2&&housing::unhoused(w,homes)==1,"unmet demand visible");
        check(housing::valid(w,s->sites,s->shelter_conditions,homes),"consistent roster");
        auto fixture=std::make_unique<integrated::Simulation>();
        check(fixture->restore(*s,{}),"restore fixture");
        namespace cp=storage::integrated_checkpoint;
        const auto bytes=cp::encode(*fixture,1);auto restored=cp::decode(bytes);
        check(restored.simulation&&cp::encode(*restored.simulation,1)==bytes,"nonzero housing roundtrip");
        for(unsigned n=0;n<120;++n)check(fixture->step(60)&&restored.simulation->step(60),"replay");
        check(cp::encode(*fixture,2)==cp::encode(*restored.simulation,2),"exact replay");
        // Death vacates a bed; the other physically present adult can claim it.
        child.health=0;archive_death(w,child,DeathCause::starvation);
        child=Citizen{};w.descendant_count=0;
        housing::reconcile(w,s->sites,s->shelter_conditions,homes);
        check(housing::home(homes,3)<0&&housing::home(homes,2)==int(k)&&homes.departed==1,"death and replacement");
        w.tick+=100*infrastructure::wear_interval;
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"ruin");
        housing::reconcile(w,s->sites,s->shelter_conditions,homes);
        check(housing::occupied(homes,k)==0&&housing::unhoused(w,homes)==2&&homes.departed==3,"ruin releases beds");
        check(housing::valid(w,s->sites,s->shelter_conditions,homes),"final accounting");
        std::cout<<"PASS bounded housing occupancy, family claims, vacancy, ruin and checkpoint replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
