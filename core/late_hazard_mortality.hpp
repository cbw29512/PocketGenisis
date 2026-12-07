#pragma once
#if !defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) || !defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
#error "Late hazard finalization requires shared hazard attribution"
#endif
#include "mortality.hpp"
#include "population.hpp"

namespace genesis::hazard_death {
// A later hazard must never repeat ordinary aging, healing, deprivation,
// delivery or conception. Actual exposure and evidence reservation remain
// the responsibility of the source owner before it calls apply().
// Only cancel lost gestations. Do NOT call update_lifecycle again, since
// that would grant another birth or conception opportunity this tick.
inline void cancel_lost_gestations(World& w) noexcept {
    std::size_t write=0;
    for(std::size_t i=0;i<w.pregnancy_count;++i){
        const auto p=w.pregnancies[i];
        if(!live_citizen(w,p.parent1)||!live_citizen(w,p.parent2)){
            if(w.lost_gestations<UINT64_MAX)++w.lost_gestations;
        }else w.pregnancies[write++]=p;
    }
    for(auto i=write;i<w.pregnancy_count;++i)w.pregnancies[i]={};
    w.pregnancy_count=write;
}
inline bool finalize_late(World& w,const HazardFatalities& proof) noexcept {
    if(w.pregnancy_count>w.pregnancies.size())return false;
    if(!update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},true,nullptr,&proof,true))
        return false;
    cancel_lost_gestations(w);
    return true;
}
}
