#define PG_AQUATIC_HABITAT_PROBE
#include "freshwater.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace fw=genesis::freshwater;
namespace rw=genesis::regional_weather;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        hydrology::Cell channel{};channel.runoff=32;
        check(fw::habitat::capacity(channel,rw::Kind::normal)==8,"normal catchment");
        check(fw::habitat::capacity(channel,rw::Kind::drought)==2,"drought reduces support");
        channel.runoff=0;
        check(!fw::habitat::capacity(channel,rw::Kind::rain),"dry geography cannot create habitat");
        auto w=std::make_unique<World>();
        auto s=std::make_unique<fw::State>();
        auto network=std::make_unique<hydrology::State>();
        constexpr std::size_t i=0;
        network->cells[i].runoff=32;
        w->tick=600;
        // Find a normal weather seed; deterministic and bounded test setup.
        bool found=false;
        for(unsigned seed=0;seed<100;++seed){
            w->seed=seed;
            const rw::Cache weather{seed};
            if(weather.at(w->tick,i)==rw::Kind::normal){found=true;break;}
        }
        check(found,"normal weather fixture");
        s->cells[i]={1,4,16};s->initial=4;s->forage_initial=16;
        w->tiles[i].water=0;
        fw::pulse(*w,*s,true,network.get());
        check(s->cells[i].fish==4&&!s->water_deaths&&!s->food_deaths&&fw::valid(*s),
              "empty drinking inventory does not drain the river");
        check(w->tiles[i].water==0,"habitat does not grant drinking water");
        network->cells[i].runoff=0;
        w->tick=1200;
        fw::pulse(*w,*s,true,network.get());
        check(!s->cells[i].fish&&s->water_deaths==4&&fw::valid(*s),
              "lost aquatic support can kill fish");
        network->cells[i].runoff=32;
        w->tick=1800;
        fw::pulse(*w,*s,true,network.get());
        check(!fw::population(*s)&&fw::valid(*s),"no spontaneous return after extinction");
        std::cout<<"PASS: aquatic support, water inventory separation and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
