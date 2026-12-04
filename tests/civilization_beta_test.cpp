#define PG_INFANT_CARE_PROBE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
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
        auto& w=s->world;auto& worker=w.founders[0];
        const auto tile=construction::location(worker);
        auto& stock=w.tiles[tile];
        w.tick=1;s->cadence=60;s->laws=world_step::persistable_laws(s->cadence);stock.wood=30;stock.stone=30;
        // Controlled knowledge fixture; every subsequent material and labor
        // change uses the real engine transactions, not injected counters.
        s->knowledge.known[0]=discovery::tech_bit(discovery::stone_tools)|
            discovery::tech_bit(discovery::shelter);
        auto event=construction::advance(w,s->knowledge,s->sites);
        check(event.kind==construction::EventKind::started&&event.type==construction::hut,"start hut");
        unsigned actions=0;
        while(actions<40&&event.kind!=construction::EventKind::completed){
            ++w.tick;++actions;event=construction::advance(w,s->knowledge,s->sites);
        }
        check(actions==33&&event.kind==construction::EventKind::completed,"actual construction benefit");
        check(stock.wood==22&&stock.stone==25,"construction and implement materials paid");
        check(s->sites.implements[0].crafted==1&&s->sites.implements[0].assisted==8,"real tool wear");
        const auto slot=unsigned(construction::hut);
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"condition created");
        housing::reconcile(w,s->sites,s->shelter_conditions,s->residences);
        check(housing::home(s->residences,worker.id)==int(slot),"local resident");
        w.tick+=10*infrastructure::wear_interval;
        check(infrastructure::sync_shelters(s->shelter_conditions,s->sites,w.tick),"building ages");
        check(infrastructure::maintain(w,s->knowledge,s->sites,s->shelter_conditions,s->upkeep,worker),"repair");
        check(stock.wood==21&&stock.stone==24&&s->upkeep.roles[slot].manager==worker.id,"paid maintenance and appointment");
        check(s->shelter_conditions[slot].remaining==100,"condition restored");
        auto fixture=std::make_unique<integrated::Simulation>();
        check(fixture->restore(*s,{}),"admit combined state");
        namespace cp=storage::integrated_checkpoint;
        check(cp::version==10&&cp::rules==19,"exact combined device schema with freshwater shoreline rules");
        auto bytes=cp::encode(*fixture,1);auto restored=cp::decode(bytes);
        check(restored.simulation&&cp::encode(*restored.simulation,1)==bytes,"nonzero combined checkpoint");
        for(unsigned i=0;i<600;++i)check(fixture->step(60)&&restored.simulation->step(60),"continuation");
        check(cp::encode(*fixture,2)==cp::encode(*restored.simulation,2),"exact combined continuation");
        auto old=bytes;old[4]=6;old[5]=0;
        const auto crc=storage::crc32(old,old.size()-4);
        for(unsigned i=0;i<4;++i)old[old.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
        check(!cp::decode(old).simulation,"previous upkeep layout refused");
        // Version 8 had the same civilization rules but no canonical surfaces.
        // Even a valid CRC must not admit an incompatible layout.
        old=bytes;old[4]=8;old[5]=0;
        const auto prior_crc=storage::crc32(old,old.size()-4);
        for(unsigned i=0;i<4;++i)old[old.size()-4+i]=static_cast<std::uint8_t>(prior_crc>>(8*i));
        check(!cp::decode(old).simulation,"previous terrain-free combined schema refused");
        std::cout<<"PASS combined tools, paid construction, residence, upkeep, responsibility and replay\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
