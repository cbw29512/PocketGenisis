#define PG_GARDEN_SANCTUARY_PROBE
#include "../core/discovery.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        World world{};initialize(world,17);world.tick=20*ticks_per_year;
        founder_policy::Sanctuary sanctuary{0,0,3,3,founder_policy::Phase::founding};
        for(auto& founder:world.founders){
            founder.x=1;founder.y=1;founder.hunger=0;founder.thirst=0;
            founder.health=100;founder.action=Action::idle;
        }
        auto& stock=world.tiles[std::size_t(1)*width+1];
        stock.food=stock.wood=stock.stone=100;
        d::State state{};
        (void)d::advance(world,state,d::probe_cadence,&sanctuary);
        check(!state.job.active&&state.attempts==0,
              "legacy Founder research started inside Eden");
        state.job={0,static_cast<std::uint8_t>(d::fire),0,true,world.tick-1};
        ++world.tick;
        (void)d::advance(world,state,d::probe_cadence,&sanctuary);
        check(state.job.active&&state.job.work==0&&state.job.last_work_tick==world.tick,
              "legacy Founder research did not pause inside Eden");
        world.founders[0].x=4;
        ++world.tick;
        (void)d::advance(world,state,d::probe_cadence,&sanctuary);
        check(state.job.active&&state.job.work==1,
              "legacy Founder research did not resume outside Eden");
        std::cout<<"PASS legacy Founder research is blocked inside Eden\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL legacy Garden research boundary: "<<e.what()<<'\n';return 1;
    }
}
