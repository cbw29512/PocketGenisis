#define PG_AGE_NUTRITION_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#include "../core/ecology.hpp"
#include "../core/tile_climate.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;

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
        // Geometry, not occupant identity, selects the local microclimate.
        for(unsigned season=0;season<4;++season){
            const auto tick=season*ticks_per_year/4;
            const auto inside=climate::tile_at_tick(0,0,255,tick,&sanctuary);
            const auto outside=climate::tile_at_tick(1,0,255,tick,&sanctuary);
            check(inside.sanctuary&&inside.temperature==220&&inside.season==0,
                  "Eden microclimate changed with the calendar");
            check(!outside.sanctuary&&outside.temperature==
                  climate::ambient_at_tick(0,height,255,tick),
                  "Eden temperature leaked onto an adjacent tile");
            check(!climate::tile_at_tick(0,0,255,tick).sanctuary,
                  "Disabled sanctuary changed the climate");
        }
        const founder_policy::Sanctuary invalid{};
        check(!climate::tile_at_tick(0,0,0,0,&invalid).sanctuary,
              "Invalid sanctuary footprint changed the climate");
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
        check(world.descendants[3].hunger==0&&world.descendants[3].thirst==0,
              "Existing Founder-born minor did not retain full food and hydration");
        check(world.descendants[0].food_exposure==0&&
              world.descendants[0].water_exposure==0&&
              world.descendants[3].food_exposure==0&&
              world.descendants[3].water_exposure==0,
              "Protected occupants retained starvation/dehydration exposure");
        check(world.descendants[1].hunger>=40&&world.descendants[1].thirst>=40,
              "Infant outside Eden was incorrectly replenished");
        check(world.tiles[0].food==eden_food&&world.tiles[0].water==eden_water&&
              world.tiles[1].food==outside_food&&world.tiles[1].water==outside_water,
              "Protected occupants or care depleted finite resource stocks");
        update_mortality(world,NoRecoveryBonus{},ExistingOldAge{},true);
        check(world.archive_count==0&&world.descendants[0].health==100,
              "Protected infant suffered starvation/dehydration mortality");

        // Outside dependents cannot follow a parent back into Eden.
        auto& entering=world.descendants[1];
        entering.x=1;entering.y=0;entering.action=Action::idle;
        entering.parent1=1;entering.parent2=90;
        entering.hunger=40;entering.thirst=40;
        check(detail::step_survival_checked(world,valid,NoDiscretionaryWork{},
                  NoReserveFood{},true,&sanctuary),"Eden entry tick failed");
        check(entering.x==1&&entering.y==0&&entering.hunger>=40&&entering.thirst>=40,
              "Outside infant entered Eden or gained abundance");
        // Legal departure must not permit the reverse movement.
        {
            const SanctuaryMovementScope boundary{world,&sanctuary};
            auto visitor=adult_inside;
            check(move_toward(world,visitor,1,0),"Eden exit blocked");
            check(!move_toward(world,visitor,0,0)&&visitor.x==1,
                  "Departed Pixel re-entered Eden");
        }
        check(!world.movement_sanctuary,"Movement scope leaked into world state");

        // Care transport is not an alternate entrance to Eden.
        {
            World transport_world{};initialize(transport_world,0xED7u);
            const founder_policy::Sanctuary larger{
                0,0,2,2,founder_policy::Phase::founding
            };
            const SanctuaryMovementScope boundary{transport_world,&larger};
            auto infant=citizen(8,0,2,0); // outside, adjacent to carrier
            auto carrier=citizen(9,0,1,0); // inside Eden
            check(!transport_dependent(transport_world,infant,carrier)&&
                  infant.x==2&&infant.y==0,
                  "Care transport bypassed the one-way Eden boundary");
            auto departed=citizen(10,0,1,1);
            auto outside_carrier=citizen(11,0,2,1);
            check(transport_dependent(transport_world,departed,outside_carrier)&&
                  departed.x==2&&departed.y==1,
                  "Care transport incorrectly blocked permanent departure");
        }

        std::cout<<"PASS Eden location protection and resource conservation\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Eden sanctuary needs: "<<e.what()<<'\n';
        return 1;
    }
}
