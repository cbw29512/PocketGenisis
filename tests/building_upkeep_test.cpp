#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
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
        auto& w=s->world;auto& p=w.founders[0];
        const auto tile=construction::location(p);
        auto& hut=s->sites.sites[construction::hut];
        hut={construction::Stage::complete,tile,0,40,1,41,41};
        w.tick=41+25*infrastructure::wear_interval;s->cadence=60;
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"age");
        auto& c=s->shelter_conditions[construction::hut];
        auto& stock=w.tiles[tile];stock.wood=5;stock.stone=5;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"untrained worker");
        s->knowledge.known[0]=discovery::tech_bit(discovery::shelter);
        p.thirst=12;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"urgent survival");
        p.thirst=0;stock.stone=0;
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"no materials");
        stock.stone=5;
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"paid local upkeep");
        check(c.remaining==85&&stock.wood==4&&stock.stone==4&&p.action==Action::maintain,"one repair, one action");
        check(s->upkeep.last_worker[construction::hut]==1,"actual responsible worker");
        check(!infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,p),"no double action");
        check(infrastructure::valid_upkeep(s->upkeep,s->shelter_conditions),"provenance");
        auto a=std::make_unique<integrated::Simulation>();
        check(a->restore(*s,{}),"restore controlled fixture");
        namespace cp=storage::integrated_checkpoint;
        const auto bytes=cp::encode(*a,1);auto b=cp::decode(bytes);
        check(b.simulation&&cp::encode(*b.simulation,1)==bytes,"exact upkeep codec");
        for(unsigned i=0;i<120;++i)check(a->step(60)&&b.simulation->step(60),"replay");
        check(cp::encode(*a,2)==cp::encode(*b.simulation,2),"deterministic upkeep continuation");
        s->upkeep.last_worker[construction::hut]=0;
        check(!integrated::valid(*s),"missing repair identity refused");
        std::cout<<"PASS building upkeep cost, qualification, labor and checkpoint replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
