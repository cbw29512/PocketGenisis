#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WORLD_EVENT_SPECTRUM_PROBE
#include "freshwater.hpp"
#include "world_event_spectrum_effects.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace s=event_spectrum;
namespace f=freshwater;
namespace w=wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto world=std::make_unique<World>();initialize(*world,42);
        auto base=std::make_unique<f::State>();
        auto boost=std::make_unique<f::State>();
        for(std::size_t i=0;i<base->cells.size();++i){
            base->cells[i]={1,4,16};
            base->initial+=4;base->forage_initial+=16;
            world->tiles[i].water=100;
        }
        *boost=*base;
        auto adverse=std::make_unique<f::State>(*base);
        const auto reduced=s::modifier(17).rates;
        world->tick=3600;
        const annual_world::Rates ordinary{};
        const auto rates=s::modifier(997).rates;
        f::pulse(*world,*base,false,nullptr,&ordinary);
        f::pulse(*world,*boost,false,nullptr,&rates);
        f::pulse(*world,*adverse,false,nullptr,&reduced);
        check(adverse->births<base->births&&f::valid(*adverse)&&
              adverse->forage_eaten==adverse->initial+adverse->births,
              "adverse fish recruitment preserves population and forage conservation");
        check(base->births==base->cells.size()&&boost->births>base->births,
              "qualified fish birth requests reach actual producer");
        check(f::valid(*base)&&f::valid(*boost),"fish population and forage conservation");
        check(boost->forage_eaten==boost->initial+boost->births,"all new fish consume forage");
        const auto fish_births=boost->births;
        f::pulse(*world,*boost,false,nullptr,&rates);
        check(boost->births==fish_births,"duplicate fish pulse rejected");
        for(auto& t:world->tiles)t.water=0;
        world->tick+=3600;
        f::pulse(*world,*boost,false,nullptr,&rates);
        check(boost->births==fish_births&&f::valid(*boost),"no fish births without water");
        f::State empty{};f::pulse(*world,empty,false,nullptr,&rates);
        check(!empty.births&&f::valid(empty),"no spontaneous fish");
        w::Totals normal{},modified{};
        for(std::size_t i=0;i<1000;++i){
            w::WildlifeTile first{},second{};
            first.count[w::rabbit]=second.count[w::rabbit]=4;
            Tile x{},y{};x.food=x.water=y.food=y.water=100;
            w::budget::pulse(first,x,normal,3600,i,ordinary.wild_births);
            w::budget::pulse(second,y,modified,3600,i,rates.wild_births);
            // Rabbits share quarter-unit rations, rounded separately for
            // existing animals and new recruits. Verify actual debits at
            // that native unit instead of assuming one unit per rabbit.
            const auto base_cost=w::budget::demand(4,w::rabbit);
            check(first.count[w::rabbit]>=4&&second.count[w::rabbit]>=4,
                  "fed adults survive");
            const auto normal_cost=base_cost+w::budget::demand(first.count[w::rabbit]-4,w::rabbit);
            const auto modified_cost=base_cost+w::budget::demand(second.count[w::rabbit]-4,w::rabbit);
            check(x.food==100-normal_cost&&x.water==x.food&&
                  y.food==100-modified_cost&&y.water==y.food,
                  "every rabbit group including recruits pays its native ration");
        }
        check(normal.births&&modified.births>normal.births&&modified.food==modified.water,
              "actual wild recruitment response");
        w::WildlifeTile scarce{};scarce.count[w::rabbit]=4;
        Tile stock{};w::Totals denied{};
        w::budget::pulse(scarce,stock,denied,3600,0,rates.wild_births);
        check(!denied.births,"no resource-free wildlife");
        std::cout<<"SPECTRUM_ECOLOGY fish="<<base->births<<":"<<fish_births
                 <<" wild="<<normal.births<<":"<<modified.births<<"\n";
        std::cout<<"PASS actual fish and wildlife effects, conservation and scarcity\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
