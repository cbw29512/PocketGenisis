#pragma once
#include "garden_repopulation.hpp"
#include "ecology.hpp"
#include "natural_balance_mortality.hpp"

namespace genesis::garden {
// ADL renewal policy: protected land never produces extractable stock.
struct SanctuaryRenewal {
    const founder_policy::Sanctuary& sanctuary;
};
inline void renew_tile(Tile& t,Production& p,std::size_t i,std::uint64_t tick,
                       unsigned food,unsigned water,unsigned wood,
                       const SanctuaryRenewal& policy) noexcept {
    if(founder_policy::contains(policy.sanctuary,
        static_cast<std::uint16_t>(i%width),static_cast<std::uint16_t>(i/width)))return;
    genesis::renew_tile(t,p,i,tick,food,water,wood,NaturalFoodRenewal{});
}
// Use the existing birthday hazard rather than a predetermined death age.
// Primitive median remains provisional until local technology is wired.
struct GardenOldAge {
    bool operator()(const World& w,const Citizen& c) const noexcept {
        return natural_balance_mortality::due(w.seed,c.id,c.birth_tick,w.tick,
            ticks_per_year,natural_balance_mortality::primitive_lab_median,c.health!=0);
    }
};
// Mortals who can still reach or remain in reproductive adulthood.
// Temporary hunger is not a reason to treat them as finished.
inline std::size_t reproductive_candidates(const World& w) noexcept {
    std::size_t candidates=0;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(c.health&&life_stage(c,w.tick)<LifeStage::elder) ++candidates;
    }
    return candidates;
}
// A recovery cohort is unnecessary while at least two mortal citizens
// can reach or remain in reproductive adulthood.
inline bool has_reproductive_future(const World& w) noexcept {
    return reproductive_candidates(w)>=2;
}
// The sanctuary is not an ordinary settlement or gathering location.
inline void enforce_boundary(World& w,const founder_policy::Sanctuary& s) noexcept {
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(founder_policy::protected_child(c,w.tick)) {
            if(!founder_policy::contains(s,c.x,c.y)) {c.x=s.x;c.y=s.y;}
        } else if(founder_policy::contains(s,c.x,c.y)) {
            c.x=s.columns;c.action=Action::move;
        }
    }
}
// Lab-only policy: explicit cohort size; no hidden population floor.
// Production viability and persistent phase require separate qualification.
inline bool step(World& w,founder_policy::Sanctuary& s,Production& p,
                 std::size_t cohort) noexcept {
    if(!founder_policy::valid(s)||s.x||s.y||s.columns>=width||
       !cohort||cohort>descendant_capacity||!valid_population(w)||
       w.tick==std::numeric_limits<std::uint64_t>::max()) return false;
    for(const auto& f:w.founders)
        if(!founder_policy::contains(s,f.x,f.y))return false;
    enforce_boundary(w,s);
    if(!detail::step_world_observed(w,p,valid_population,
        [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
        NoRecoveryBonus{},SanctuaryRenewal{s},GardenOldAge{},
        founder_policy::MortalParentAdmission{},true))return false;
    enforce_boundary(w,s);
    if(s.phase==founder_policy::Phase::observing&&!has_reproductive_future(w))
        s.phase=founder_policy::Phase::repopulating;
    if(s.phase!=founder_policy::Phase::observing) {
        // The requested cohort completes founding or recovery. The pair
        // threshold above only decides when an established world needs help,
        // so a cohort of one is not held in founding after its birth.
        const auto viable=reproductive_candidates(w);
        if(w.descendant_count>=cohort&&viable>=cohort)s.phase=founder_policy::Phase::observing;
        else if(w.tick%600==0) {
            const auto result=schedule_founder_gestation(w,s);
            // Busy is normal while a Watcher pregnancy is underway.
            // Capacity exhaustion must not masquerade as successful recovery.
            if(result!=ScheduleResult::scheduled&&result!=ScheduleResult::busy)
                return false;
        }
    }
    return true;
}
}
