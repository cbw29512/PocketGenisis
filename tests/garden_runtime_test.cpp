#define PG_PHYSICAL_SURFACE_PROBE
#define PG_REALISTIC_GESTATION_PROBE
#include "../core/ecology.hpp"
#include "../core/garden_runtime.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace g=genesis::garden;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static World land_world(std::uint64_t seed){
    World world{};initialize(world,seed);
    world.surface_rules=physical_surface_rules_id;
    world.founders[0].x=5;world.founders[0].y=5;
    world.founders[1].x=5;world.founders[1].y=5;
    world.tiles[1].surface=Surface::ocean;world.tiles[1].water_body_id=1;
    world.tiles[width].surface=Surface::ocean;world.tiles[width].water_body_id=1;
    world.tiles[2].food=17;world.tiles[2].water=9;
    world.tiles[2].wood=8;world.tiles[2].stone=4;
    return world;
}
static Citizen child(std::uint64_t id,std::uint64_t born,std::uint16_t x,std::uint16_t y){
    Citizen c{};c.id=id;c.parent1=1;c.parent2=2;c.birth_tick=born;
    c.x=x;c.y=y;c.health=100;c.lifespan_years=70;c.action=Action::idle;
    return c;
}
int main(){
    try{
        auto world=land_world(41);g::State state{};
        check(g::initialize_integrated_sanctuary(world,state),"Garden site selection failed");
        check(state.sanctuary.x==2&&state.sanctuary.y==0,
              "site selection did not skip a land tile without a land exit");
        check(state.sanctuary.columns==3&&state.sanctuary.rows==3,
              "sanctuary is not a 3x3 region");
        check(world.founders[0].x==4&&world.founders[1].x==4&&
              world.founders[0].y==0&&world.founders[1].y==0,
              "Founders were not placed on the sanctuary's land exit edge");
        for(unsigned y=0;y<3;++y)for(unsigned x=2;x<5;++x) {
            const auto& cleared=world.tiles[std::size_t(y)*width+x];
            check(!cleared.food&&!cleared.water&&!cleared.wood&&!cleared.stone,
                  "sanctuary retained extractable starting resources");
        }
        check(g::valid_for_world(world,state),"new Garden state failed validation");

        world.tick=600;
        check(g::complete_integrated_tick(world,state),"first Founder gestation failed");
        check(world.pregnancy_count==1,"founding phase did not schedule a pregnancy");
        world.tick=1200;
        check(g::complete_integrated_tick(world,state),"active pregnancy tick failed");
        check(world.pregnancy_count==1,"a second Founder pregnancy was scheduled concurrently");

        auto family=land_world(42);g::State family_state{};
        check(g::initialize_integrated_sanctuary(family,family_state),"family Garden initialization failed");
        family.tick=200;
        family.descendants[0]=child(3,100,static_cast<std::uint16_t>(family_state.sanctuary.x+2),family_state.sanctuary.y);
        family.descendants[1]=child(4,200,static_cast<std::uint16_t>(family_state.sanctuary.x+2),family_state.sanctuary.y);
        family.descendant_count=2;family.next_citizen_id=5;
        check(g::complete_integrated_tick(family,family_state),"newborn registration failed");
        check(family_state.pending_count==2&&
              family_state.sanctuary.phase==founder_policy::Phase::founding,
              "two living descendants prematurely closed the founding phase");
        check(g::valid_for_world(family,family_state),"protected childhood state invalid");

        const auto first_due=family_state.pending[0].adulthood_tick;
        family.tick=first_due;
        check(g::complete_integrated_tick(family,family_state),"first adult departure failed");
        const auto& first=family.descendants[0];
        check(first.id==3&&first.x==5&&first.y==0&&first.action==Action::move,
              "adult did not leave by one legal land step");
        check(family_state.pending_count==1&&g::valid_for_world(family,family_state),
              "first departure corrupted the pending-child queue");
        family.tick=family_state.pending[0].adulthood_tick;
        check(g::complete_integrated_tick(family,family_state),"second adult departure failed");
        check(family_state.pending_count==0&&g::valid_for_world(family,family_state),
              "adult children remained in the sanctuary queue");

        Citizen later{};later.id=5;later.parent1=3;later.parent2=4;
        later.birth_tick=1;later.x=10;later.y=10;later.health=100;
        later.lifespan_years=70;later.action=Action::idle;
        family.descendants[2]=later;family.descendant_count=3;family.next_citizen_id=6;
        ++family.tick;
        check(g::complete_integrated_tick(family,family_state),"new unrelated birth cursor failed");
        const auto dead=family.descendants[2];
        const auto death_tick=family.tick;
        family.descendant_count=2;
        family.archive[0]={dead,death_tick,DeathCause::disease};family.archive_count=1;
        // Exercise recovery after an established Garden loses viability.
        family_state.sanctuary.phase=founder_policy::Phase::observing;
        family.tick=100+55*ticks_per_year;
        check(g::complete_integrated_tick(family,family_state),"repopulation transition failed");
        check(family_state.sanctuary.phase==founder_policy::Phase::repopulating,
              "loss of reproductive viability did not trigger repopulation");
        check(g::valid_for_world(family,family_state),"repopulating Garden failed validation");

        auto inconsistent=family_state;
        inconsistent.sanctuary.phase=founder_policy::Phase::founding;
        check(g::valid_for_world(family,inconsistent),
              "below-target founding fixture failed validation");
        inconsistent.sanctuary.phase=founder_policy::Phase::observing;
        check(!g::valid_for_world(family,inconsistent),
              "observing phase accepted fewer than twenty reproductive candidates");

        auto elders=land_world(43);g::State elder_state{};
        check(g::initialize_integrated_sanctuary(elders,elder_state),
              "elder-descendant Garden initialization failed");
        elders.tick=55*ticks_per_year+1;
        elders.descendants[0]=child(3,1,static_cast<std::uint16_t>(elder_state.sanctuary.x+3),
                                    elder_state.sanctuary.y);
        elders.descendants[1]=child(4,1,static_cast<std::uint16_t>(elder_state.sanctuary.x+4),
                                    elder_state.sanctuary.y);
        elders.descendant_count=2;elders.next_citizen_id=5;
        elder_state.next_birth_id=5;
        elder_state.sanctuary.phase=founder_policy::Phase::observing;
        check(!g::valid_for_world(elders,elder_state),
              "observing phase accepted two older living descendants");
        g::update_phase(elders,elder_state);
        check(elder_state.sanctuary.phase==founder_policy::Phase::repopulating,
              "two living older descendants did not move the Garden into repopulation");
        check(g::valid_for_world(elders,elder_state),
              "repopulating phase with no reproductive future failed validation");

        // An adult Founder child is no longer protected. Its death is archived,
        // then the repopulating Garden schedules the Founders' next gestation.
        auto adult_world=land_world(44);g::State adult_state{};
        check(g::initialize_integrated_sanctuary(adult_world,adult_state),
              "adult mortality Garden initialization failed");
        adult_world.tick=18*ticks_per_year+1;
        auto adult_child=child(3,1,5,0);
        adult_child.health=1;
        adult_child.diseases[0].illness=6;
        adult_child.diseases[0].immunity=0;
        adult_child.diseases[0].resistance=0;
        adult_world.descendants[0]=adult_child;
        adult_world.descendant_count=1;adult_world.next_citizen_id=4;
        adult_state.next_birth_id=4;
        adult_state.sanctuary.phase=founder_policy::Phase::repopulating;
        adult_world.tiles[5].food=100;adult_world.tiles[5].water=100;
        check(g::valid_for_world(adult_world,adult_state),
              "adult Founder child fixture failed Garden validation");
        bool stepped=false;
        for(unsigned i=0;i<600&&adult_world.descendant_count;++i) {
            Production produced{};
            stepped=detail::step_world_observed(adult_world,produced,valid_population,
                [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
                NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},
                founder_policy::MortalParentAdmission{},true);
            check(stepped,"adult mortality world tick failed");
        }
        check(!adult_world.descendant_count&&adult_world.archive_count==1&&
              adult_world.archive[0].citizen.id==3&&
              adult_world.archive[0].cause==DeathCause::disease,
              "adult Founder descendant did not die and enter the archive");
        check(g::complete_integrated_tick(adult_world,adult_state),
              "adult death was not reconciled with Garden state");
        check(adult_state.sanctuary.phase==founder_policy::Phase::repopulating&&
              adult_state.archive_count_seen==adult_world.archive_count,
              "adult death did not trigger Garden repopulation");
        if(!adult_world.pregnancy_count) {
            const auto next_schedule=((adult_world.tick+599)/600)*600;
            adult_world.tick=next_schedule;
            check(g::complete_integrated_tick(adult_world,adult_state),
                  "repopulating Garden did not schedule Founder gestation");
        }
        check(adult_world.pregnancy_count==1&&
              adult_world.pregnancies[0].parent1==1&&adult_world.pregnancies[0].parent2==2&&
              valid_population(adult_world)&&g::valid_for_world(adult_world,adult_state),
              "repopulating Garden did not retain one valid Founder pregnancy");

        std::cout<<"PASS Garden site, gestation, protected childhood, adult departure and phase transitions\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Garden runtime: "<<e.what()<<'\n';return 1;
    }
}
