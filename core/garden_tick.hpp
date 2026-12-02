#pragma once
#include "garden_repopulation.hpp"
#include "ecology.hpp"

namespace genesis::garden {
// Lab-only policy: explicit cohort size; no hidden population floor.
// Production viability and persistent phase require separate qualification.
inline bool step(World& w,founder_policy::Sanctuary& s,Production& p,
                 std::size_t cohort) noexcept {
    if(!founder_policy::valid(s)||s.x||s.y||s.columns>=width||
       !cohort||cohort>descendant_capacity||!valid_population(w)||
       w.tick==std::numeric_limits<std::uint64_t>::max()) return false;
    for(const auto& f:w.founders)
        if(!founder_policy::contains(s,f.x,f.y))return false;
    // Departure is an explicit boundary transfer, before ordinary survival.
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(c.parent1==1&&c.parent2==2&&
           life_stage(c,w.tick)>=LifeStage::adult&&
           founder_policy::contains(s,c.x,c.y)) {
            c.x=s.columns;
            c.action=Action::move;
        }
    }
    if(!detail::step_world_observed(w,p,valid_population,
        [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
        NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},
        founder_policy::MortalParentAdmission{},true))return false;
    // Transfer newly mature children at the same tick as adulthood.
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(c.parent1==1&&c.parent2==2&&
           life_stage(c,w.tick)>=LifeStage::adult&&
           founder_policy::contains(s,c.x,c.y)) {
            c.x=s.columns;
            c.action=Action::move;
        }
    }
    // Conservative lab restart only on complete mortal extinction.
    if(s.phase==founder_policy::Phase::observing&&!w.descendant_count)
        s.phase=founder_policy::Phase::repopulating;
    if(s.phase!=founder_policy::Phase::observing) {
        if(w.descendant_count>=cohort)s.phase=founder_policy::Phase::observing;
        else if(w.tick%600==0)(void)schedule_founder_gestation(w,s);
    }
    return true;
}
}
