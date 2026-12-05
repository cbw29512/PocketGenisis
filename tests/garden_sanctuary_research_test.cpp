#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
#include "../core/discovery.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
static Citizen citizen(std::uint64_t id,std::uint64_t born,
                       std::uint16_t x,std::uint16_t y){
    Citizen c{};
    c.id=id;c.birth_tick=born;c.x=x;c.y=y;
    c.health=100;c.lifespan_years=70;c.action=Action::idle;
    return c;
}
int main(){
    try{
        const founder_policy::Sanctuary sanctuary{
            0,0,1,1,founder_policy::Phase::founding
        };
        World world{};initialize(world,0xED4u);
        world.tick=20*ticks_per_year;
        for(auto& founder:world.founders){founder.x=0;founder.y=0;}
        world.tiles[1].food=100;world.tiles[1].water=100;
        world.tiles[1].wood=100;world.tiles[1].stone=100;
        auto researcher=citizen(3,0,0,0);
        researcher.parent1=1;researcher.parent2=2;
        world.descendants[0]=researcher;
        world.descendant_count=1;world.next_citizen_id=4;
        d::State knowledge{};
        knowledge.last_teaching=world.tick;
        const auto rng_before=world.streams[research].state;
        (void)d::advance(world,knowledge,1,&sanctuary);
        check(!knowledge.attempts&&!knowledge.experiment_count&&
              world.streams[research].state==rng_before,
              "Research started or consumed RNG inside Eden");

        world.descendants[0].x=1;
        knowledge.last_teaching=world.tick;
        knowledge.last_opportunity=0;
        (void)d::advance(world,knowledge,1,&sanctuary);
        check(knowledge.attempts==1&&knowledge.experiment_count==1,
              "Research did not resume normal admission outside Eden");
        auto& experiment=knowledge.experiments[0];
        experiment.work=static_cast<std::uint8_t>(d::work_required-1);
        experiment.last_work_tick=world.tick;
        world.descendants[0].x=0;
        ++world.tick;
        (void)d::advance(world,knowledge,1,&sanctuary);
        check(knowledge.experiment_count==1&&
              knowledge.experiments[0].work==d::work_required-1&&
              knowledge.experiments[0].last_work_tick==world.tick&&
              !knowledge.successes&&!knowledge.failures,
              "Active research advanced or was abandoned inside Eden");
        world.descendants[0].x=1;
        ++world.tick;
        (void)d::advance(world,knowledge,1,&sanctuary);
        check(!knowledge.experiment_count&&
              knowledge.successes+knowledge.failures==1,
              "Paused research did not resume outside Eden");

        std::cout<<"PASS Eden research admission and pause/resume\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Eden research rules: "<<e.what()<<'\n';
        return 1;
    }
}
