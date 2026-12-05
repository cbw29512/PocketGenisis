#define PG_GARDEN_SANCTUARY_PROBE
#include "../core/construction_work.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
int main(){
    try{
        World world{};initialize(world,0xED5u);world.tick=1000;
        for(auto& founder:world.founders){founder.x=0;founder.y=0;}
        const founder_policy::Sanctuary sanctuary{
            0,0,1,1,founder_policy::Phase::founding
        };
        for(unsigned tile=1;tile<=2;++tile){
            world.tiles[tile].food=100;world.tiles[tile].water=100;
            world.tiles[tile].wood=100;world.tiles[tile].stone=100;
        }
        d::State state{};state.last_teaching=world.tick;
        const auto rng_before=world.streams[research].state;
        (void)d::advance(world,state,1,&sanctuary);
        check(!state.attempts&&!state.job.active&&
              world.streams[research].state==rng_before,
              "Founder research started inside Eden");

        world.founders[0].x=1;world.founders[1].x=2;
        state.last_opportunity=0;state.last_teaching=world.tick;
        (void)d::advance(world,state,1,&sanctuary);
        check(state.attempts==1&&state.job.active,
              "Founder research was not eligible outside Eden");
        const auto owner=state.job.owner;
        const auto work=state.job.work;
        world.founders[owner].x=0;world.founders[owner].y=0;
        ++world.tick;
        (void)d::advance(world,state,1,&sanctuary);
        check(state.job.active&&state.job.work==work&&
              state.job.last_work_tick==world.tick,
              "Founder research advanced or stalled out inside Eden");
        check(!d::economy_paused(state,&world,&sanctuary),
              "Paused Founder research froze the outside economy");
        construction::State sites{};
        world.tiles[0]=Tile{};
        check(!d::ReserveWork{state,1,&sanctuary}(world,world.founders[owner]),
              "Paused research reserved an Eden occupant's work");
        // No building is admitted from this empty fixture; the important
        // contract is that the nested policy does not reserve paused research.
        check(!construction::ReserveWork{state,sites,1,&sanctuary}(world,world.founders[owner]),
              "Construction policy reserved paused research inside Eden");
        world.founders[owner].x=1;
        ++world.tick;
        (void)d::advance(world,state,1,&sanctuary);
        check(state.job.active&&state.job.work==work+1,
              "Founder research did not resume outside Eden");
        check(d::economy_paused(state,&world,&sanctuary),
              "Active outside Founder research lost its existing economy priority");
        std::cout<<"PASS legacy Founder research is location-gated\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL legacy Eden research gate: "<<e.what()<<'\n';
        return 1;
    }
}
