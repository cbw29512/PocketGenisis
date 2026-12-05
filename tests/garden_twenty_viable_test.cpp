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
        static_assert(garden::sanctuary_columns==1&&garden::sanctuary_rows==1,
                      "Eden must remain exactly one tile");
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
        const auto& eden=s.garden.sanctuary;
        check(eden.columns==1&&eden.rows==1,"Eden footprint changed with occupancy");
        std::size_t occupants=0;
        for(const auto& f:s.world.founders)
            occupants+=f.health&&founder_policy::contains(eden,f.x,f.y);
        for(std::size_t i=0;i<s.world.descendant_count;++i){
            const auto& c=s.world.descendants[i];
            occupants+=c.health&&founder_policy::contains(eden,c.x,c.y);
            check(c.hunger==0&&c.thirst==0,"protected Eden child has unmet needs");
        }
        check(occupants==22,"one-tile Eden must hold both founders and twenty mortal children");
        // Advance through an additional founder scheduling opportunity.
        const auto next=s.world.tick+1200;
        while(sim->state().world.tick<next)
            check(world_step::step(*sim,cadence),"observing tick failed");
        check(sim->state().world.descendant_count==20&&
              !sim->state().world.pregnancy_count,"observing Garden created extra child");
        // Census boundaries are independent of the birth transaction. A
        // fixture copies the real cohort and tests eligibility transitions
        // without altering the authoritative simulation or saving this copy.
        auto census=std::make_unique<World>(sim->state().world);
        auto policy=sim->state().garden;
        --census->descendant_count;
        garden::update_phase(*census,policy);
        check(policy.sanctuary.phase==founder_policy::Phase::repopulating,
              "nineteen viable mortals did not reopen the Garden");
        check(garden::needs_replenishment(*census),"nineteen without gestation did not need replenishment");
        // Counter-only admission fixture; pregnancy legality is independently
        // enforced by the existing gestation transaction.
        census->pregnancy_count=1;
        check(!garden::needs_replenishment(*census),"nineteen plus pending delivery overscheduled");
        census->pregnancy_count=0;
        ++census->descendant_count;
        check(!garden::needs_replenishment(*census),"twenty viable mortals requested replenishment");
        garden::update_phase(*census,policy);
        check(policy.sanctuary.phase==founder_policy::Phase::observing,
              "twentieth viable mortal did not close the Garden");
        const auto actual=sim->state().world.tick;
        check(actual<18*ticks_per_year,"founding cohort not ready before adulthood");
        std::cout<<"PASS census threshold and actual cohort tick="<<actual<<'\n';
        std::cout<<"PASS actual twenty-mortal founding cohort and no overshoot\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL Garden twenty-mortal cohort: "<<error.what()<<'\n';
        return 1;
    }
}
