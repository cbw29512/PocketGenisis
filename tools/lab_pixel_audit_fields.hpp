#pragma once
#include "../core/world.hpp"
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
#include "../core/career_policy.hpp"
#endif
#include <ostream>

namespace genesis::lab::pixel_audit {
// Append raw persisted values to the existing evidence row. The header
// and writer share this module so future field additions stay aligned.
// No RNG, new state, hidden observer feedback, or inferred diagnosis.
inline void header(std::ostream& out) {
    out<<",guardian_since_tick,birth_outcome";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<",clothing_issued_tick,clothing_made,clothing_received,combat_inclination_natal,military_organization,military_first_enlisted,military_enlisted,military_ended,military_terms,military_training_ticks,military_duty_ticks,military_last_action,military_last_promotion,military_prior_occupation,military_grade,military_status,military_admission_asset,military_admission_chair,military_admission_mandate,military_admission_strength,military_admission_inclination,military_consent_faces,military_consent_roll";
#endif
#ifdef PG_FATIGUE_PROBE
    out<<",rest_intent";
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
    out<<",remembered_food_tile_plus_one,remembered_water_tile_plus_one";
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    out<<",maintenance_learned";
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    out<<",last_conception_tick";
#endif
#ifdef PG_SKILLS_PROBE
    out<<",gathering_yield_remainder";
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    for(auto role:career::work_time::roles)
        out<<",career_role_"<<role<<"_paid_ticks";
    out<<",career_last_paid_tick";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<",career_occupation,career_occupation_since,career_last_paid_role,career_retired_since,career_support_site";
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    for(auto role:career::work_time::roles)
        out<<",career_role_"<<role<<"_paid_rank";
#endif
#endif
    for(std::size_t i=0;i<disease_count;++i)
        out<<",disease_"<<i<<"_illness_pulses,disease_"<<i
           <<"_immunity_pulses,disease_"<<i<<"_resistance";
}
inline void values(std::ostream& out,const Citizen& c) {
    out<<','<<c.guardian_since_tick<<','<<unsigned(c.birth_outcome);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<','<<c.garment.issued<<','<<c.garment.made<<','<<c.garment.received<<','<<unsigned(c.combat_inclination);
    const auto& service=c.military_service;
    out<<','<<service.organization<<','<<service.first_enlisted<<','<<service.enlisted
       <<','<<service.ended<<','<<service.terms<<','<<service.training<<','<<service.duty
       <<','<<service.last_action<<','<<service.last_promotion<<','<<service.prior_occupation
       <<','<<unsigned(service.grade)<<','<<unsigned(service.status)
       <<','<<service.admission.asset<<','<<service.admission.chair<<','<<service.admission.mandate
       <<','<<unsigned(service.admission.strength)<<','<<unsigned(service.admission.inclination)
       <<','<<unsigned(service.admission.faces)<<','<<unsigned(service.admission.roll);
#endif
#ifdef PG_FATIGUE_PROBE
    out<<','<<unsigned(c.rest_intent);
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
    out<<','<<c.remembered.food<<','<<c.remembered.water;
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    out<<','<<unsigned(c.maintenance_learned);
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    out<<','<<c.last_conception_tick;
#endif
#ifdef PG_SKILLS_PROBE
    const auto* gathering=skills::find(c.skills,skills::Id::gathering);
    out<<','<<unsigned(gathering?gathering->remainder:0);
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    for(auto count:c.career_time.ticks)out<<','<<count;
    out<<','<<c.career_time.last_tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<','<<c.career_time.occupation<<','<<c.career_time.occupation_since<<','<<c.career_time.last_role<<','<<c.career_time.retired_since<<','<<c.career_time.support_site;
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    for(auto count:c.career_time.ticks)
        out<<','<<unsigned(career::paid_rank(count,ticks_per_year));
#endif
#endif
    for(const auto& d:c.diseases)
        out<<','<<d.illness<<','<<d.immunity<<','<<unsigned(d.resistance);
}
}
