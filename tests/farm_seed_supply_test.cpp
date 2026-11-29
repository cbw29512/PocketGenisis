#define PG_FARM_SEED_SUPPLY_PROBE
#include "../core/integrated_profile.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles)t.food=0;
        w->tick=20*ticks_per_year;
        auto& c=w->founders[0];c.x=10;c.y=10;
        construction::State sites{};discovery::State knowledge{};
        knowledge.known[0]=discovery::tech_bit(discovery::farming);
        auto& plot=sites.sites[construction::field];
        plot.stage=construction::Stage::complete;plot.tile=construction::location(c);
        auto& stock=w->tiles[plot.tile];auto& donor=w->tiles[plot.tile+1];
        stock.food=0;stock.water=80;donor.food=40;
        agriculture::State crop{};
        using agriculture::Task;
        check(agriculture::task(*w,sites,crop,w->tick)==Task::supply_seed,"depleted field has recovery task");
        c.hunger=12;
        check(agriculture::work(*w,knowledge,sites,crop,c)==Task::none,"survival precedes work");
        c.hunger=0;c.x=9;
        check(agriculture::work(*w,knowledge,sites,crop,c)==Task::none,"no remote transfer");
        c.x=10;
        for(unsigned i=0;i<4;++i){
            check(agriculture::work(*w,knowledge,sites,crop,c)==Task::supply_seed,"paid transfer");
            ++w->tick;
        }
        check(stock.food==14&&donor.food==26&&crop.seed_delivered==14&&
              !crop.plants&&!crop.food&&!crop.last_work,"exact conserved transport, no crop credit");
        check(agriculture::work(*w,knowledge,sites,crop,c)==Task::plant,"recovered planting");
        for(unsigned i=0;i<3;++i){
            w->tick+=agriculture::work_interval;
            check(agriculture::work(*w,knowledge,sites,crop,c)==Task::tend,"tending");
        }
        w->tick+=agriculture::work_interval;
        check(agriculture::work(*w,knowledge,sites,crop,c)==Task::harvest&&agriculture::valid(crop),"real harvest");
        stock.food=0;donor.food=24;
        check(agriculture::task(*w,sites,crop,w->tick)==Task::none,"donor reserve protected");
        donor.food=40;
        check(agriculture::task(*w,sites,crop,w->tick+3*ticks_per_year/4)==Task::none,"no winter restock work");
        std::cout<<"PASS: depleted field recovery, source reserve, real harvest and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
