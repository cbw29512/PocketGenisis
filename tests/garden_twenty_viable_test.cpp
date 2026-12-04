#include "../tools/lab_full_statistics.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
static void check(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
int main(){
    try{
        static_assert(garden::observing_descendants==20);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"world creation failed");
        constexpr auto cadence=discovery::normal_cadence;
        // Use the real founding lifecycle, not fabricated adults or births.
        // Twenty sequential 31,500-tick gestations fit before year sixteen.
        const auto deadline=16*ticks_per_year;
        while(sim->state().world.descendant_count<20&&sim->state().world.tick<deadline){
            check(world_step::step(*sim,cadence),"founding tick failed");
            const auto& s=sim->state();
            check(s.world.descendant_count<=20,"Garden overshot founding target");
            check(s.world.pregnancy_count<=1,"duplicate founder gestation");
            check(s.world.archive_count==0,"protected child died");
            check(s.knowledge.attempts==0,"research before adulthood");
        }
        const auto& s=sim->state();
        check(s.world.descendant_count==20&&s.world.next_citizen_id==23,
              "Garden failed to deliver twenty real mortal identities");
        check(s.garden.pending_count==20&&
              s.garden.sanctuary.phase==founder_policy::Phase::observing,
              "Garden did not stop at twenty protected future adults");
        check(s.world.pregnancy_count==0,"unneeded pregnancy at target");
        check(integrated::valid(s),"twenty-mortal state failed validation");
        // Advance through an additional founder scheduling opportunity.
        const auto next=s.world.tick+1200;
        while(sim->state().world.tick<next)
            check(world_step::step(*sim,cadence),"observing tick failed");
        check(sim->state().world.descendant_count==20&&
              !sim->state().world.pregnancy_count,"observing Garden created extra child");
        std::cout<<"PASS actual twenty-mortal founding cohort and no overshoot\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL Garden twenty-mortal cohort: "<<error.what()<<'\n';
        return 1;
    }
}
