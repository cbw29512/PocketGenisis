#include "../tools/lab_full_statistics.hpp"
#include "lab_ecology_component_checks.hpp"
#include "../core/resource_search.hpp"
#include "../core/land_movement.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"admitted world");
        // Use the actual full profile, real survival and conception, not a
        // manufactured adult fixture. Stop after the first recorded birth.
        constexpr auto limit=2*ticks_per_year;
        while(sim->state().world.next_citizen_id==3&&sim->state().world.tick<limit)
            check(world_step::step(*sim,lab::full_engine::default_cadence),"integrated founding tick");
        const auto& w=sim->state().world;
        if(w.next_citizen_id==3){
            std::cerr<<"FOUNDING_DIAG tick="<<w.tick<<" descendants="<<w.descendant_count
                     <<" archive="<<w.archive_count<<" sea="<<unsigned(w.sea_level)<<"\n";
            for(const auto& c:w.founders){
                const auto tile=std::size_t(c.y)*width+c.x;
                const auto food=find_resource(w,c,false),water=find_resource(w,c,true);
                std::cerr<<"FOUNDER id="<<c.id<<" xy="<<c.x<<","<<c.y
                         <<" age="<<(w.tick-c.birth_tick)<<" health="<<unsigned(c.health)
                         <<" hunger="<<unsigned(c.hunger)<<" thirst="<<unsigned(c.thirst)
                         <<" action="<<unsigned(c.action)<<" land="<<land_walkable(w,c.x,c.y)
                         <<" stock="<<w.tiles[tile].food<<","<<w.tiles[tile].water
                         <<" food_target="<<food.found<<":"<<food.x<<","<<food.y
                         <<" water_target="<<water.found<<":"<<water.x<<","<<water.y<<"\n";
            }
        }
        check(w.next_citizen_id>3,"founder-only world must reach first delivery");
        check(w.descendant_count+w.archive_count==w.next_citizen_id-3,
              "birth and archive identities reconcile");
        check(integrated::valid(sim->state()),"integrated state after delivery");
        std::cout<<"PASS full-lab founding delivery tick="<<w.tick<<'\n';
        // Controlled collapse fixture, not a claim of natural population
        // frequency. Keep the actual admitted map, seed, clock and RNG.
        // The real disease and mortality phases must archive the death.
        check(w.descendant_count==1&&w.archive_count==0,"live first generation fixture");
        auto damaged=std::make_unique<integrated::State>(sim->state());
        auto& victim=damaged->world.descendants[0];
        const auto lost_id=victim.id;
        const auto birth=victim.birth_tick;
        const auto accepted=w.seed;
        victim.health=1;victim.diseases[0].illness=6;victim.diseases[0].immunity=0;
        auto recovered=std::make_unique<integrated::Simulation>();
        check(recovered->restore(*damaged,sim->observation()),"valid controlled collapse state admitted");
        damaged.reset();
        const auto collapse_deadline=w.tick+120;
        while(recovered->state().world.descendant_count&&recovered->state().world.tick<collapse_deadline)
            check(world_step::step(*recovered,lab::full_engine::default_cadence),"collapse tick");
        const auto& collapsed=recovered->state().world;
        check(!collapsed.descendant_count&&collapsed.archive_count==1&&
              collapsed.archive[0].citizen.id==lost_id&&
              collapsed.archive[0].cause==DeathCause::disease,
              "actual death archived, no deletion or reset");
        const auto death_tick=collapsed.archive[0].death_tick;
        const auto next_id=collapsed.next_citizen_id;
        check(collapsed.seed==accepted&&next_id==lost_id+1,"original world identity retained");
        // No injected successor and no RNG manipulation. Use the same
        // engine, resources and founder-bridge policy for recovery.
        const auto recovery_deadline=collapsed.tick+3*ticks_per_year;
        while(recovered->state().world.next_citizen_id==next_id&&
              recovered->state().world.tick<recovery_deadline)
            check(world_step::step(*recovered,lab::full_engine::default_cadence),"recovery tick");
        const auto& after=recovered->state().world;
        check(after.seed==accepted&&after.tick>death_tick&&after.next_citizen_id==next_id+1,
              "new identity issued after collapse");
        check(after.descendant_count==1&&after.descendants[0].id==next_id&&
              after.descendants[0].parent1==1&&after.descendants[0].parent2==2,
              "actual living founder successor");
        check(after.archive_count==1&&after.archive[0].citizen.id==lost_id&&
              after.archive[0].citizen.birth_tick==birth&&after.archive[0].death_tick==death_tick,
              "previous Pixel history preserved");
        check(integrated::valid(recovered->state()),"recovered full-lab state valid");
        std::cout<<"PASS full-lab controlled collapse and recovery tick="<<after.tick<<'\n';
        lab::ecology_checks::qualify(*recovered);
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
