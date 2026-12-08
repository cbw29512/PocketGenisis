#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../benchmarks/elecrow/observer_population.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace cp=storage::lab_full_checkpoint;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"immediate integrated Genesis rejected");
        check(sim->configure_cadence(ticks_per_year),"cadence binding rejected");
        const auto& s=sim->state();
        check(s.world.tick==0&&s.world.descendant_count==20&&s.world.next_citizen_id==23&&
              s.garden.genesis_count==1&&s.garden.last_genesis_id==3&&!s.garden.last_genesis_tick&&!s.garden.pending_count&&
              !s.world.pregnancy_count&&s.garden.sanctuary.phase==founder_policy::Phase::observing,
              "initial cohort not committed at tick zero");
        for(unsigned i=0;i<20;++i){
            const auto& c=s.world.descendants[i];
            check(founder_created(c)&&life_stage(c,0)==LifeStage::adult&&
                !founder_policy::contains(s.garden.sanctuary,c.x,c.y),"initial adult admission");
        }
        const auto initial_population=observer::population_stats(s.world);
        check(initial_population.created==20&&!initial_population.live_births&&
              !initial_population.fatal_births&&initial_population.stages[3]==20,
              "observer counted created adults as births or infants");
        auto initial=cp::encode(*sim);auto zero=cp::decode(initial);
        check(cp::encode(*zero->state)==initial,"tick-zero full checkpoint differs");
        for(unsigned i=0;i<600;++i)check(sim->step(ticks_per_year),"initial integrated tick failed");
        const auto bytes=cp::encode(*sim);auto restored=cp::decode(bytes);
        auto replay=std::make_unique<integrated::Simulation>();
        check(cp::install(*replay,*restored),"integrated restore rejected");
        for(unsigned i=0;i<600;++i){
            check(sim->step(ticks_per_year),"continued tick failed");
            check(replay->step(ticks_per_year),"restored tick failed");
        }
        check(cp::encode(*sim)==cp::encode(*replay),"full checkpoint replay diverged");
        // Isolated Garden boundary fixture: actual initial roster, recorded
        // deaths at tick one, no world reset, no fabricated new identities.
        auto world=std::make_unique<World>(zero->state->world);
        auto eden=zero->state->garden;
        world->tick=1;
        for(unsigned i=0;i<19;++i){
            auto c=world->descendants[i];c.health=0;c.thirst=100;
            world->archive[world->archive_count++]={c,1,DeathCause::dehydration};
        }
        world->descendants[0]=world->descendants[19];
        for(unsigned i=1;i<20;++i)world->descendants[i]=Citizen{};
        world->descendant_count=1;
        check(garden::complete_integrated_tick(*world,eden)&&world->descendant_count==1&&
              world->next_citizen_id==23&&eden.last_genesis_id==3,"one survivor triggered creation");
        auto last=world->descendants[0];last.health=0;last.thirst=100;
        world->archive[world->archive_count++]={last,1,DeathCause::dehydration};
        world->descendants[0]=Citizen{};world->descendant_count=0;
        check(garden::complete_integrated_tick(*world,eden)&&world->descendant_count==20&&
              world->archive_count==20&&world->next_citizen_id==43&&eden.last_genesis_id==23&&
              eden.last_genesis_tick==1&&eden.genesis_count==2&&valid_population(*world),"extinction recovery failed");
        check(garden::valid_for_world(*world,eden),"recovery Garden invalid");
        const auto recovered_population=observer::population_stats(*world);
        check(recovered_population.created==40&&!recovered_population.live_births&&
              recovered_population.deaths==20&&recovered_population.death_stages[3]==20,
              "observer lost archived creations or counted them as biological births");
        --eden.genesis_count;
        check(!garden::valid_for_world(*world,eden),"forged generation count accepted");
        std::cout<<"PASS integrated immediate Genesis, full checkpoint replay, zero-only Garden recovery\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL Genesis integration: "<<e.what()<<'\n';return 1;}
}
