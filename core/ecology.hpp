#pragma once
#include "survival.hpp"
#include "lifecycle.hpp"
#include "mortality.hpp"
#include "founder_policy.hpp"

namespace genesis {
struct Production {
    std::uint64_t food{}, water{}, wood{};
#ifdef PG_LAND_WATER_BUDGET_PROBE
    // Transient per-renewal fluxes; not new per-tile or persistent state.
    std::uint64_t water_incoming{},water_evaporated{},water_overflow{};
#endif
};
// Natural cap only limits new production; it does not destroy existing stock.
inline unsigned renew_stock(std::uint16_t& stock,unsigned amount,unsigned cap=100) noexcept {
    if(stock>=cap) return 0;
    const auto added=std::min(amount,cap-stock);
    stock=static_cast<std::uint16_t>(stock+added);
    return added;
}
// Cultivated land may suppress wild food renewal without changing water/wood.
struct NaturalFoodRenewal {
    constexpr bool operator()(std::size_t) const noexcept {return true;}
};
// Default renewal transaction preserves the previous uniform rules.
// Alternate policy overloads may specialize this through ADL.
template<class Renewal>
inline void renew_tile(Tile& t,Production& p,std::size_t i,std::uint64_t,
                       unsigned food,unsigned water,unsigned wood,const Renewal& renewal) noexcept {
    if(renewal(i)) p.food+=renew_stock(t.food,food);
    p.water+=renew_stock(t.water,water);
    p.wood+=renew_stock(t.wood,wood);
}
// Shared scheduled renewal, also used by isolated nature-only experiments.
template<class Renewal>
inline void renew_natural_stocks(World& w,Production& produced,const Renewal& renewal) noexcept {
    if(w.tick%60)return;
    constexpr unsigned food[]={2,2,1,0};
    constexpr unsigned water[]={3,1,2,2};
    constexpr unsigned wood[]={1,1,0,0};
    const auto global=season(w);
    // Calculate the local season once per row, preserving row-major order.
    for(unsigned row=0;row<height;++row) {
        const auto s=calendar::simulation_from_global(global,row,height);
        const auto end=std::size_t(row+1)*width;
        for(std::size_t i=std::size_t(row)*width;i<end;++i)
            renew_tile(w.tiles[i],produced,i,w.tick,food[s],water[s],wood[s],renewal);
    }
}
// Optional observation only: phase boundaries are not saved state or rules.
enum class TickPhase : std::size_t { survival, disease, mortality, lifecycle, renewal, count };
// One authoritative tick; natural renewal happens after citizen consumption.
namespace detail {
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
struct NoHumanWildlife {
    bool due(const World&) const noexcept {return false;}
    bool operator()(World&,hazard_death::WildlifeFatalities&,bool) const noexcept {return true;}
};
#endif
// The optional post-mortality owner runs before deliveries/conception.
// Default preserves existing profiles and all legacy caller signatures.
struct NoAfterMortality {
    bool operator()(World&) const noexcept {return true;}
};
// An explicit old-age policy follows the same ordered tick as the legacy rule.
// Existing callers retain their original behavior; disposable tests may opt in.
template<class Validate,class Observe,class Work=NoDiscretionaryWork,
         class Food=NoReserveFood,class Recovery=NoRecoveryBonus,
         class Renewal=NaturalFoodRenewal,class OldAge=ExistingOldAge,
         class ParentAdmission=LegacyParentAdmission,
         class HealingCeiling=UnrestrictedHealing
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
         ,class Hazard=NoHumanWildlife
#endif
         ,class AfterMortality=NoAfterMortality
         >
inline bool step_world_observed(World& w,Production& produced,const Validate& validate,
                                const Observe& observe,const Work& work={},const Food& reserve_food={},
                                const Recovery& recovery={},const Renewal& renewal={},
                                const OldAge& old_age={},const ParentAdmission& admit={},bool protect_watchers=false,
                                const founder_policy::Sanctuary* sanctuary=nullptr
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
                                ,const Hazard& hazard={}
#endif
                                ,const HealingCeiling& ceiling={}
                                ,const AfterMortality& after_mortality={}
                                ) noexcept {
    produced={};
    if(!step_survival_checked(w,validate,work,reserve_food,protect_watchers,sanctuary)) return false;
    observe(TickPhase::survival);
    DiseaseFatalities disease_fatalities;
    if(!advance_diseases(w,protect_watchers,&disease_fatalities
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                         ,sanctuary
#endif
                         ))return false;
    observe(TickPhase::disease);
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    if(hazard.due(w)){
        hazard_death::WildlifeFatalities fatal{};
        if(!hazard(w,fatal,protect_watchers)||
           !update_mortality(w,recovery,old_age,protect_watchers,&disease_fatalities,&fatal
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
                             ,false
#endif
                             ,ceiling))return false;
    }else
#endif
    if(!update_mortality(w,recovery,old_age,protect_watchers,&disease_fatalities
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
                         ,nullptr
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
                         ,false
#endif
#endif
                         ,ceiling)) return false;
    if(!after_mortality(w))return false;
    observe(TickPhase::mortality);
    update_lifecycle(w,admit,protect_watchers);
    observe(TickPhase::lifecycle);
    if(w.tick%60!=0) {observe(TickPhase::renewal);return true;}
    renew_natural_stocks(w,produced,renewal);
    observe(TickPhase::renewal);
    return true;
}
template<class Validate>
inline bool step_world_checked(World& w,Production& produced,const Validate& validate) noexcept {
    return step_world_observed(w,produced,validate,[](TickPhase) noexcept {});
}
} // namespace detail
} // namespace genesis
#include "world_step.hpp"
