#include "../tools/lab_full_statistics.hpp"
#include "lab_ecology_component_checks.hpp"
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
        // manufactured child fixture. Stop after the first recorded birth.
        constexpr auto limit=2*ticks_per_year;
        while(sim->state().world.next_citizen_id==3&&sim->state().world.tick<limit)
            check(world_step::step(*sim,lab::full_engine::default_cadence),"integrated founding tick");
        const auto& w=sim->state().world;
        check(w.next_citizen_id>3,"founder-only world must reach first delivery");
        check(w.descendant_count+w.archive_count==w.next_citizen_id-3,
              "birth and archive identities reconcile");
        check(integrated::valid(sim->state()),"integrated state after delivery");
        check(sim->state().garden.pending_count==1,
              "first Founder child was not registered for protected childhood");
        std::cout<<"PASS full-lab founding delivery tick="<<w.tick<<'\n';

        // Severe disease exposure must not kill or debilitate a Founder-born
        // child before the 18-year adulthood boundary.
        auto stressed=std::make_unique<integrated::State>(sim->state());
        auto& child=stressed->world.descendants[0];
        const auto child_id=child.id;
        const auto accepted=w.seed;
        child.health=1;child.diseases[0].illness=6;
        child.diseases[0].immunity=0;child.diseases[0].resistance=0;
        auto protected_sim=std::make_unique<integrated::Simulation>();
        check(protected_sim->restore(*stressed,sim->observation()),
              "valid protected-child stress state admitted");
        const auto deadline=stressed->world.tick+120;
        stressed.reset();
        while(protected_sim->state().world.tick<deadline)
            check(world_step::step(*protected_sim,lab::full_engine::default_cadence),
                  "protected-child stress tick");
        const auto& protected_world=protected_sim->state().world;
        const auto& protected_child=protected_world.descendants[0];
        check(protected_world.descendant_count==1&&protected_world.archive_count==0&&
              protected_child.id==child_id,
              "protected Garden child died or lost its identity");
        check(protected_child.health==100&&protected_child.hunger==0&&
              protected_child.thirst==0&&!is_ill(protected_child),
              "protected Garden child retained disease or survival damage");
        check(protected_world.seed==accepted&&protected_world.next_citizen_id==child_id+1,
              "protected childhood changed world identity or issued a phantom birth");
        check(protected_sim->state().garden.pending_count==1&&
              protected_sim->state().garden.sanctuary.phase==founder_policy::Phase::founding,
              "protected childhood queue or founding phase was lost");
        check(integrated::valid(protected_sim->state()),
              "full-lab protected-child state failed integrated validation");
        std::cout<<"PASS full-lab protected childhood under disease stress tick="
                 <<protected_world.tick<<'\n';
        lab::ecology_checks::qualify(*protected_sim);
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
