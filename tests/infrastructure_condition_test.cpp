#include "../core/infrastructure_condition.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
    try{
        World w{};initialize(w,42);
        discovery::State knowledge{};
        construction::State sites{};
        auto& worker=w.founders[0];
        auto& site=sites.sites[construction::hut];
        const auto tile=construction::location(worker);
        site={construction::Stage::complete,tile,0,40,1,41,41};
        infrastructure::Condition c{};
        check(infrastructure::capacity(c,100)==0,"unbuilt service");
        check(infrastructure::initialize(c,site),"initialize finished building");
        check(!infrastructure::initialize(c,site),"no reset of existing condition");
        w.tick=41+25*infrastructure::wear_interval;
        check(infrastructure::age(c,site,w.tick)&&c.remaining==75,"elapsed wear");
        check(infrastructure::capacity(c,20)==15,"reduced throughput");
        check(infrastructure::age(c,site,w.tick)&&c.remaining==75,"no duplicate wear");
        check(!infrastructure::age(c,site,w.tick-1),"reject time reversal");
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"unknown blueprint");
        knowledge.known[0]=discovery::tech_bit(discovery::shelter);
        auto& stock=w.tiles[tile];stock.wood=2;stock.stone=2;
        ++worker.x;
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"remote repair denied");
        --worker.x;
        worker.hunger=12;
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"urgent needs");
        worker.hunger=0;
        stock.wood=0;
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"no free repair");
        stock.wood=2;
        check(infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"paid repair");
        check(c.remaining==85&&stock.wood==1&&stock.stone==1&&infrastructure::valid(c),"conserved repair");
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"duplicate work denied");
        w.tick+=100*infrastructure::wear_interval;
        check(infrastructure::age(c,site,w.tick)&&!c.remaining&&infrastructure::valid(c),"ruin persists");
        check(infrastructure::capacity(c,20)==0,"ruin delivers no service");
        check(!infrastructure::repair(w,knowledge,sites,construction::hut,worker,c),"ruin requires reconstruction");
        check(stock.wood==1&&stock.stone==1,"no debit on rejection");
        std::cout<<"PASS infrastructure condition, paid repair and ruin invariants\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
