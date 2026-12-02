#define PG_SHELTER_CONDITION_PROBE
#include "../storage/integrated_checkpoint.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"create");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& w=state->world;auto& p=w.founders[0];
        const auto tile=construction::location(p);
        auto& hut=state->sites.sites[construction::hut];
        hut={construction::Stage::complete,tile,0,40,1,41,41};
        w.tick=41+25*infrastructure::wear_interval;state->cadence=60;state->laws=world_step::persistable_laws(state->cadence);
        check(infrastructure::sync_shelters(state->shelter_conditions,state->sites,w.tick),"age");
        auto& condition=state->shelter_conditions[construction::hut];
        check(condition.remaining==75,"wear");
        unsigned count=0;
        for(unsigned i=0;i<100;++i)count+=infrastructure::shelter_slots(state->shelter_conditions,i)[construction::hut];
        check(count==150,"fractional capacity");
        auto slots=infrastructure::shelter_slots(state->shelter_conditions,0);
        slots[construction::hut]=0;
        shelter::Recovery recovery{state->sites,state->sheltered,{},&slots};
        p.health=90;recovery(p);check(p.health==90,"no unavailable service");
        auto restored=std::make_unique<integrated::Simulation>();
        check(restored->restore(*state,{}),"restore controlled state");
        namespace cp=storage::integrated_checkpoint;
        auto bytes=cp::encode(*restored,1);
        auto decoded=cp::decode(bytes);
        check(bool(decoded.simulation),"decode versioned condition");
        check(cp::encode(*decoded.simulation,1)==bytes,"exact roundtrip");
        for(unsigned i=0;i<120;++i)check(restored->step(60)&&decoded.simulation->step(60),"integrated step");
        check(cp::encode(*restored,2)==cp::encode(*decoded.simulation,2),"replay");
        std::cout<<"PASS shelter condition service capacity and checkpoint replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
