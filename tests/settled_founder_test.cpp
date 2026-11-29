#define PG_INFANT_CARE_PROBE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_REALISTIC_GESTATION_PROBE
#define PG_SETTLED_FOUNDER_PROBE
#include "../core/integrated_world.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        construction::State sites{};
        infrastructure::Shelters conditions{};
        housing::State beds{};
        settlement::State visits{};
        const unsigned k=construction::hut;
        auto& hut=sites.sites[k];
        hut.tile=construction::location(a);
        hut.stage=construction::Stage::complete;
        hut.started=1;hut.finished=2;hut.last_work=2;
        hut.work=construction::blueprints[construction::hut].work;
        w->tick=3;
        check(infrastructure::sync_shelters(conditions,sites,w->tick),"real shelter condition");
        check(housing::admit(*w,sites,conditions,beds,k,a),"real bed claim");
        auto& stock=w->tiles[hut.tile];stock.food=stock.water=50;
        auto prefer=[&](Citizen& c){return settled_founder::prefer_home(*w,sites,conditions,beds,c,visits);};
        check(prefer(a)&&a.action==Action::idle,"quiet time at home");
        w->tick=7;
        check(!prefer(a),"exploration opportunity");
        w->tick=8;
        ++a.x;
        check(prefer(a)&&a.action==Action::move&&construction::location(a)==hut.tile&&
              visits.steps==1&&visits.arrivals==1,"one real homeward movement");
        a.action=Action::idle;stock.food=0;
        check(!prefer(a),"food scarcity overrides locality");
        stock.food=50;stock.water=0;
        check(!prefer(a),"water scarcity overrides locality");
        stock.water=50;a.hunger=12;
        check(!prefer(a),"urgent need overrides locality");
        a.hunger=0;a.health=20;
        check(!prefer(a),"incapacitation overrides locality");
        a.health=100;
        check(!prefer(b),"no artificial home for other founder");
        w->tick=hut.finished+100*infrastructure::wear_interval;
        check(infrastructure::sync_shelters(conditions,sites,w->tick),"real deterioration to ruin");
        check(conditions[k].remaining==0,"ruin condition");
        check(!prefer(a),"ruined shelter ignored");
        check(stock.food==50&&stock.water==50,"policy does not create or consume stocks");
        std::cout<<"PASS residence, exploration, real movement, urgency and scarcity\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
