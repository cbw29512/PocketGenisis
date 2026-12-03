#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_WILDLIFE_BUDGET_PROBE
#include "../core/freshwater.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;
namespace a=annual_world;
namespace f=freshwater;
namespace w=wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static a::Event find_event(const char* id,std::uint64_t& seed){
    for(seed=0;seed<1000000;++seed){
        const auto e=a::schedule(seed,1);
        if(std::string(a::selected(e.roll).id)==id&&e.tick<=21600)return e;
    }
    throw std::runtime_error("no fixture event");
}
int main(){
    try{
        auto world=std::make_unique<World>();
        auto fish=std::make_unique<f::State>();
        auto baseline=std::make_unique<f::State>();
        for(const auto* id:{"fish_breeding_boom","poor_fish_breeding"}){
            std::uint64_t seed{};const auto e=find_event(id,seed);
            initialize(*world,seed);
            *fish=f::State{};
            for(std::size_t i=0;i<fish->cells.size();++i){
                fish->cells[i]={1,4,16};
                fish->initial+=4;fish->forage_initial+=16;
                world->tiles[i].water=100;
            }
            *baseline=*fish;
            world->tick=((e.tick+3599)/3600)*3600;
            f::pulse(*world,*fish);
            world->seed=0;
            while(a::active(a::schedule(world->seed,1),world->tick).fish_births!=100)++world->seed;
            f::pulse(*world,*baseline);
            const auto normal=baseline->births;
            const auto actual=fish->births;
            check(normal==fish->cells.size(),"one baseline recruit per cell");
            check(a::selected(e.roll).fish_births>100?actual>normal:actual<normal,
                  "real fish births respond to event");
            check(f::valid(*fish)&&f::valid(*baseline),"fish and food conservation");
            check(fish->forage_eaten==fish->initial+fish->births,"new fish pay food");
            // Existing zero-water admission must still defeat a favorable roll.
            for(auto& tile:world->tiles)tile.water=0;
            world->seed=seed;world->tick+=3600;
            const auto births=fish->births;
            f::pulse(*world,*fish);
            check(fish->births==births&&f::valid(*fish),"no free fish in drought");
        }
        for(const auto* id:{"wildlife_breeding_boom","poor_wildlife_breeding"}){
            std::uint64_t seed{};const auto e=find_event(id,seed);
            const auto tick=((e.tick+3599)/3600)*3600;
            const auto percent=a::active(e,tick).wild_births;
            w::Totals normal{},modified{};
            for(std::size_t i=0;i<1000;++i){
                w::WildlifeTile first{},second{};
                first.count[w::rabbit]=second.count[w::rabbit]=4;
                Tile x{},y{};x.food=x.water=y.food=y.water=100;
                w::budget::pulse(first,x,normal,tick,i,100);
                w::budget::pulse(second,y,modified,tick,i,percent);
                check(first.count[w::rabbit]>=4&&second.count[w::rabbit]>=4,"living recruits");
                check(x.food==x.water&&y.food==y.water,"paid food and water");
            }
            // Tile phase can stagger breeding; use the actual baseline total.
            check(normal.births&& (percent>100?modified.births>normal.births:modified.births<normal.births),
                  "actual wildlife births respond to event");
            check(modified.food==modified.water,"actual wildlife cost totals");
            w::WildlifeTile empty{};empty.count[w::rabbit]=4;Tile stock{};w::Totals denied{};
            w::budget::pulse(empty,stock,denied,tick,0,105);
            check(!denied.births,"no resource-free recruits");
        }
        std::cout<<"PASS annual fish and wildlife breeding effects with real resource costs\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
