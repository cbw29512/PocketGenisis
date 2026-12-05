#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
#include "../core/ecology.hpp"
#include "../core/discovery.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y){
    Citizen c{};c.id=id;c.parent1=1;c.parent2=2;c.birth_tick=1;
    c.x=x;c.y=y;c.health=100;c.lifespan_years=70;c.action=Action::idle;
    return c;
}
static Citizen infant(std::uint64_t id,std::uint64_t a,std::uint64_t b,
                      std::uint64_t born,std::uint16_t x,std::uint16_t y){
    Citizen c{};c.id=id;c.parent1=a;c.parent2=b;c.birth_tick=born;
    c.x=x;c.y=y;c.health=100;c.lifespan_years=70;c.action=Action::idle;
    return c;
}
int main(){
    try{
        World world{};initialize(world,91);world.tick=20*ticks_per_year;
        founder_policy::Sanctuary sanctuary{0,0,3,3,founder_policy::Phase::founding};
        for(auto& founder:world.founders){
            founder.x=2;founder.y=1;founder.hunger=100;founder.thirst=100;
        }
        world.descendants[0]=adult(3,1,1);
        world.descendants[1]=adult(4,3,1);
        world.descendants[2]=adult(5,1,1);
        world.descendants[3]=infant(6,3,4,19*ticks_per_year,1,2);
        world.descendants[4]=infant(7,3,4,19*ticks_per_year,20,20);
        world.descendant_count=5;world.next_citizen_id=8;
        world.descendants[3].hunger=90;world.descendants[3].thirst=95;
        check(valid_population(world),"abundance fixture population is invalid");

        Production produced{};
        check(detail::step_world_observed(world,produced,valid_population,
            [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
            NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},
            founder_policy::MortalParentAdmission{},true,&sanctuary),
            "Garden abundance world tick failed");
        check(world.founders[0].hunger==0&&world.founders[0].thirst==0&&
              world.founders[1].hunger==0&&world.founders[1].thirst==0,
              "Founders did not remain fully fed and hydrated in Eden");
        check(world.descendants[3].hunger==0&&world.descendants[3].thirst==0,
              "non-Founder infant inside Eden did not receive abundance");
        check(world.descendants[4].hunger>0&&world.descendants[4].thirst>0,
              "infant outside Eden incorrectly received sanctuary abundance");

        auto& inside_a=world.descendants[0];
        auto& outside=world.descendants[1];
        auto& inside_b=world.descendants[2];
        inside_a.x=inside_b.x=1;inside_a.y=inside_b.y=1;
        outside.x=3;outside.y=1;
        for(auto* c:{&inside_a,&outside,&inside_b}){
            c->health=100;c->hunger=0;c->thirst=0;c->action=Action::idle;
        }
        auto& outside_stock=world.tiles[std::size_t(outside.y)*width+outside.x];
        outside_stock.wood=outside_stock.stone=outside_stock.food=100;
        d::State research{};
        const auto started=d::advance(world,research,d::probe_cadence,&sanctuary);
        check(started.kind==d::EventKind::started&&research.attempts==1&&
              research.experiment_count==1&&research.experiments[0].researcher==4,
              "research was not restricted to the adult outside Eden");

        outside.x=2;outside.y=1;++world.tick;
        (void)d::advance(world,research,d::probe_cadence,&sanctuary);
        check(research.experiment_count==1&&research.experiments[0].work==0&&
              research.experiments[0].last_work_tick==world.tick,
              "active research did not pause while its researcher was in Eden");
        outside.x=3;outside.y=1;++world.tick;
        (void)d::advance(world,research,d::probe_cadence,&sanctuary);
        check(research.experiment_count==1&&research.experiments[0].work==1,
              "paused research did not resume after leaving Eden");

        d::State archive{};
        archive.first[d::fire]={1,4};
        archive.founder_archive=d::tech_bit(d::fire);
        const auto founder_teaching=d::teach(world,archive,&sanctuary);
        check(founder_teaching.kind==d::EventKind::none&&archive.holder_count==0,
              "Founder archive taught technology from inside Eden");

        d::State peer{};
        peer.community_count=1;peer.communities[0].id=1;
        peer.holder_count=2;
        peer.holders[0]={3,d::tech_bit(d::fire),0,0};
        peer.holders[1]={5,0,0,0};
        peer.communities[0].annual[d::fire].level=1;
        const auto peer_teaching=d::teach(world,peer,&sanctuary);
        check(peer_teaching.kind==d::EventKind::none&&
              !(peer.holders[1].known&d::tech_bit(d::fire)),
              "technology was transferred between residents inside Eden");

        std::cout<<"PASS Garden abundance, infant location protection and technology boundary\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Garden abundance/research: "<<e.what()<<'\n';return 1;
    }
}
