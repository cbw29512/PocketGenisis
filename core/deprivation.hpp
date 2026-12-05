#pragma once
#include "world.hpp"
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "family_rules.hpp"
#endif
#include <algorithm>

namespace genesis::deprivation {
inline constexpr unsigned food_threshold=6000,water_threshold=600,recovery_interval=12;
inline unsigned exposure_rate(const Citizen& c,std::uint64_t tick) noexcept {
    const auto stage=life_stage(c,tick);
    const unsigned age=stage==LifeStage::infant?400:stage==LifeStage::child?200:
                       stage==LifeStage::elder?150:100;
#ifdef PG_INHERITED_CONSTITUTION_PROBE
    // Age vulnerability already applies above. Compare against an equally
    // mature reference Pixel, rather than penalizing childhood twice.
#ifdef PG_RPG_MATURATION_PROBE
    const int reference=int(50*capability_percent(c,tick,Capability::constitution)/100);
    const int effective=int(effective_score(c,c.constitution,tick,Capability::constitution));
    return age*unsigned(100+reference/2-effective/2)/100;
#else
    return age*(125u-std::min(100u,unsigned(c.constitution))/2)/100;
#endif
#else
    return age;
#endif
}
inline bool valid(const Citizen& c) noexcept {
    return c.food_exposure<food_threshold&&c.water_exposure<water_threshold&&
           c.recovery_ticks<recovery_interval;
}
inline unsigned pulse(std::uint16_t& remainder,unsigned rate,unsigned threshold) noexcept {
    const auto total=unsigned(remainder)+rate;
    remainder=static_cast<std::uint16_t>(total%threshold);
    return total/threshold;
}
// Return the cause of this tick's injury. Caller only records it if lethal.
// Need relief still requires a real existing consumption transaction.
inline DeathCause update(Citizen& c,bool immortal,std::uint64_t tick,bool ill) noexcept {
    if(!c.health)return DeathCause::old_age;
    auto rate=exposure_rate(c,tick);
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    const auto nutrition=std::min(100u,unsigned(c.nutrition_condition));
    const auto multiplier=100u+
        (family_rules::nutrition_starvation_max_percent-100u)*(100u-nutrition)/100u;
    rate=static_cast<unsigned>(std::uint64_t(rate)*multiplier/100u);
#endif
    const unsigned food=c.hunger==100?pulse(c.food_exposure,rate,food_threshold):0;
    const unsigned water=c.thirst==100?pulse(c.water_exposure,rate,water_threshold):0;
    if(c.hunger==100||c.thirst==100){
        c.recovery_ticks=0;
        const unsigned floor=immortal?1u:0u;
        c.health=static_cast<std::uint8_t>(std::max(int(floor),int(c.health)-int(food+water)));
        return water?DeathCause::dehydration:food?DeathCause::starvation:DeathCause::old_age;
    }
    if(c.hunger<=24&&c.thirst<=24&&!ill&&c.health<100){
        if(++c.recovery_ticks==recovery_interval){++c.health;c.recovery_ticks=0;}
    }else c.recovery_ticks=0;
    return DeathCause::old_age;
}
}
