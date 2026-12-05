#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
#define PG_AGE_NUTRITION_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#include "../core/ecology.hpp"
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
    c.personality[2]=0; // Keep this fixture from assigning an orphan caregiver.
    return c;
}
int main(){
    try{
        const founder_policy::Sanctuary sanctuary{
            0,0,1,1,founder_policy::Phase::founding
        };
        World world{};initialize(world,0xED3u);
        world.tick=20*ticks_per_year;
        for(auto& founder:world.founders){
            founder.x=0;founder.y=0;
            founder.hunger=100;founder.thirst=100;
            founder.personality[2]=0;
            founder.food_exposure=5999;founder.water_exposure=599;
        }
        auto protected_infant=citizen(3,world.tick-ticks_per_year,0,0);
        protected_infant.parent1=90;protected_infant.parent2=91;
        protected_infant.hunger=100;protected_infant.thirst=100;
        protected_infant.food_exposure=5999;protected_infant.water_exposure=599;
        auto outside_infant=citizen(4,world.tick-ticks_per_year,1,0);
        outside_infant.parent1=92;outside_infant.parent2=93;
        outside_infant.hunger=40;outside_infant.thirst=40;
        auto adult_inside=citizen(5,0,0,0);
        auto founder_child=citizen(6,world.tick-10*ticks_per_year,0,0);
        founder_child.parent1=1;founder_child.parent2=2;
        founder_child.hunger=100;founder_child.thirst=100;
        founder_child.food_exposure=5999;founder_child.water_exposure=599;
        world.descendants[0]=protected_infant;
        world.descendants[1]=outside_infant;
        world.descendants[2]=adult_inside;
        world.descendants[3]=founder_child;
        world.descendant_count=4;world.next_citizen_id=7;
        world.tiles[0].food=41;world.tiles[0].water=37;
        world.tiles[1].food=23;world.tiles[1].water=19;
        const auto eden_food=world.tiles[0].food,eden_water=world.tiles[0].water;
        const auto outside_food=world.tiles[1].food,outside_water=world.tiles[1].water;

        check(founder_policy::protects_sanctuary_needs(
                  world,world.founders[0],&sanctuary),
              "Founder inside Eden was not protected");
        check(founder_policy::protects_sanctuary_needs(
                  world,world.descendants[0],&sanctuary),
              "Unrelated infant inside Eden was not protected");
        check(!founder_policy::protects_sanctuary_needs(
                  world,world.descendants[1],&sanctuary),
              "Infant outside Eden received sanctuary protection");
        check(!founder_policy::protects_sanctuary_needs(
                  world,world.descendants[2],&sanctuary),
              "Unprotected adult inside Eden received infant-only needs protection");
        check(founder_policy::protects_sanctuary_needs(
                  world,world.descendants[3],&sanctuary),
              "Existing Founder-child sanctuary protection was lost");
        auto founder_child_outside=world.descendants[3];
        founder_child_outside.x=1;
        check(!founder_policy::protects_sanctuary_needs(
                  world,founder_child_outside,&sanctuary),
              "Founder-child identity bypassed the location requirement");
        auto founder_outside=world.founders[0];
        founder_outside.x=1;
        check(!founder_policy::protects_sanctuary_needs(
                  world,founder_outside,&sanctuary),
              "Founder identity bypassed the location requirement");

        const auto valid=[](const World&) noexcept {return true;};
        check(detail::step_survival_checked(world,valid,NoDiscretionaryWork{},
                  NoReserveFood{},true,&sanctuary),
              "sanctuary survival tick failed");
        check(world.founders[0].hunger==0&&world.founders[0].thirst==0&&
              world.founders[1].hunger==0&&world.founders[1].thirst==0,
              "Founders did not retain full food and hydration");
        check(world.descendants[0].hunger==0&&world.descendants[0].thirst==0,
              "Unrelated infant did not retain full food and hydration");
        check(world.descendants[0].food_exposure==0&&
              world.descendants[0].water_exposure==0&&
              world.descendants[3].food_exposure==0&&
              world.descendants[3].water_exposure==0,
              "Protected occupants retained starvation/dehydration exposure");
        check(world.descendants[3].hunger==0&&world.descendants[3].thirst==0,
              "Existing Founder-born minor did not retain full food and hydration");
        check(world.descendants[1].hunger>=40&&world.descendants[1].thirst>=40,
              "Infant outside Eden was incorrectly replenished");
        check(world.tiles[0].food==eden_food&&world.tiles[0].water==eden_water&&
              world.tiles[1].food==outside_food&&world.tiles[1].water==outside_water,
              "Protected occupants or care depleted finite resource stocks");
        update_mortality(world,NoRecoveryBonus{},ExistingOldAge{},true);
        check(world.archive_count==0&&world.descendants[0].health==100,
              "Protected infant suffered starvation/dehydration mortality");

        World research_world{};initialize(research_world,0xED4u);
        research_world.tick=20*ticks_per_year;
        for(auto& founder:research_world.founders){founder.x=0;founder.y=0;}
        research_world.tiles[1].food=100;
        research_world.tiles[1].water=100;
        research_world.tiles[1].wood=100;
        research_world.tiles[1].stone=100;
        auto researcher=citizen(3,0,0,0);
        researcher.parent1=1;researcher.parent2=2;
        research_world.descendants[0]=researcher;
        research_world.descendant_count=1;research_world.next_citizen_id=4;
        d::State knowledge{};
        knowledge.last_teaching=research_world.tick;
        const auto rng_before=research_world.streams[research].state;
        (void)d::advance(research_world,knowledge,1,&sanctuary);
        check(!knowledge.attempts&&!knowledge.experiment_count&&
              research_world.streams[research].state==rng_before,
              "Research started or consumed RNG inside Eden");

        research_world.descendants[0].x=1;
        knowledge.last_teaching=research_world.tick;
        knowledge.last_opportunity=0;
        (void)d::advance(research_world,knowledge,1,&sanctuary);
        check(knowledge.attempts==1&&knowledge.experiment_count==1,
              "Research did not resume normal admission outside Eden");
        auto& experiment=knowledge.experiments[0];
        experiment.work=static_cast<std::uint8_t>(d::work_required-1);
        experiment.last_work_tick=research_world.tick;
        research_world.descendants[0].x=0;
        ++research_world.tick;
        (void)d::advance(research_world,knowledge,1,&sanctuary);
        check(knowledge.experiment_count==1&&
              knowledge.experiments[0].work==d::work_required-1&&
              knowledge.experiments[0].last_work_tick==research_world.tick&&
              !knowledge.successes&&!knowledge.failures,
              "Active research advanced or was abandoned inside Eden");
        research_world.descendants[0].x=1;
        ++research_world.tick;
        (void)d::advance(research_world,knowledge,1,&sanctuary);
        check(!knowledge.experiment_count&&
              knowledge.successes+knowledge.failures==1,
              "Paused research did not resume outside Eden");

        std::cout<<"PASS Eden location protection, no resource debit, and research pause/resume\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Eden sanctuary rules: "<<e.what()<<'\n';
        return 1;
    }
}
