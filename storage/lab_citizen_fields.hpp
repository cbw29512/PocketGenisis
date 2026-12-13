#pragma once
// Only the complete current lab Citizen layout is admitted. Do not
// silently serialize a smaller profile using the same schema identifier.
#if !defined(PG_INHERITED_ENDURANCE_PROBE) || !defined(PG_INHERITED_PERCEPTION_PROBE) || !defined(PG_INHERITED_CONSTITUTION_PROBE) || !defined(PG_INHERITED_STRENGTH_PROBE) || !defined(PG_INHERITED_INTELLIGENCE_PROBE) || !defined(PG_PARENTAL_DEVELOPMENT_PROBE) || !defined(PG_DEPRIVATION_CLOCK_PROBE) || !defined(PG_SKILLS_PROBE) || !defined(PG_RESOURCE_MEMORY_PROBE) || !defined(PG_PORTABLE_SUPPLIES_PROBE) || !defined(PG_FATIGUE_PROBE) || !defined(PG_REPRODUCTIVE_DRIVE_PROBE) || !defined(PG_MORTAL_FARMING_PROBE) || !defined(PG_BUILDING_UPKEEP_PROBE) || defined(PG_ADVANCED_GEOLOGY_LAB_PROBE)
#error "Lab Citizen codec requires the exact qualified component layout"
#endif
#include "../core/population.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_biology {
// Signed adjustment is encoded explicitly as 0..10. No host-dependent
// signed representation, padding, or reinterpret_cast of a Citizen.
inline void aptitude_field(Writer& io,std::int8_t value){
    if(value<-5||value>5)throw std::runtime_error("invalid parental aptitude");
    io.field(static_cast<std::uint8_t>(int(value)+5));
}
inline void aptitude_field(Reader& io,std::int8_t& value){
    std::uint8_t raw{};io.field(raw);
    if(raw>10)throw std::runtime_error("invalid encoded parental aptitude");
    value=static_cast<std::int8_t>(int(raw)-5);
}
template<class IO,class Person> inline void citizen_fields(IO& io,Person& c){
    io.field(c.id);io.field(c.x);io.field(c.y);
    for(auto& trait:c.personality)io.field(trait);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(c.combat_inclination);io.field(c.permanent_wound_points);io.field(c.garment.issued);io.field(c.garment.made);io.field(c.garment.received);
    auto& service=c.military_service;
    io.field(service.organization);io.field(service.first_enlisted);io.field(service.enlisted);
    io.field(service.ended);io.field(service.terms);io.field(service.training);io.field(service.duty);
    io.field(service.last_action);io.field(service.last_promotion);io.field(service.prior_occupation);
    io.field(service.grade);io.field(service.status);
    io.field(service.admission.asset);io.field(service.admission.chair);io.field(service.admission.mandate);
    io.field(service.admission.strength);io.field(service.admission.inclination);
    io.field(service.admission.faces);io.field(service.admission.roll);
    io.field(service.replacement_asset);io.field(service.replacement_tick);io.field(service.command_since);
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    for(auto& trait:c.birth_personality)io.field(trait);
    io.field(c.personality_sequence);io.field(c.personality_tick);
#endif
    io.field(c.endurance);io.field(c.perception);io.field(c.constitution);
    io.field(c.strength);io.field(c.intelligence);
    for(auto& adjustment:c.parental_aptitude)aptitude_field(io,adjustment);
    io.field(c.childhood_meals);io.field(c.food_exposure);
    io.field(c.water_exposure);io.field(c.recovery_ticks);
    for(auto& skill:c.skills){
        io.field(skill.id);io.field(skill.xp);io.field(skill.remainder);
    }
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    for(auto& count:c.career_time.ticks)io.field(count);
    io.field(c.career_time.last_tick);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(c.career_time.occupation);io.field(c.career_time.occupation_since);io.field(c.career_time.last_role);
    io.field(c.career_time.retired_since);io.field(c.career_time.support_site);
#endif
#endif
    io.field(c.hunger);io.field(c.thirst);
    io.field(c.remembered.food);io.field(c.remembered.water);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(c.remembered.prey);io.field(c.remembered.prey_until);
#endif
    io.field(c.carried.food_until);io.field(c.carried.food);io.field(c.carried.water);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(c.carried.water_source_plus_one);io.field(c.carried.water_source_burden);
#endif
    io.field(c.fatigue);io.field(c.rest_intent);io.field(c.reproductive_drive);
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    io.field(c.last_conception_tick);
#endif
    io.field(c.farming_lessons);io.field(c.maintenance_learned);io.field(c.action);
    io.field(c.parent1);io.field(c.parent2);io.field(c.birth_tick);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    io.field(c.genesis_generation_id);io.field(c.initial_age_years);
#endif
    io.field(c.guardian_id);io.field(c.guardian_since_tick);
    io.field(c.purpose);io.field(c.health);io.field(c.lifespan_years);
    io.field(c.birth_outcome);
    for(auto& d:c.diseases){io.field(d.illness);io.field(d.immunity);io.field(d.resistance);}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(c.pending_water.tick);io.field(c.pending_water.burden);
    io.field(c.pending_water.tile_plus_one);io.field(c.pending_water.water_before);
    io.field(c.pending_water.prevention_faces);
#endif
}
// Shared suffix for resident archives, immutable segments, disk lookup
// and history fingerprints. Never let retirement drop event provenance.
template<class IO,class Death> inline void death_fields(IO& io,Death& death){
    citizen_fields(io,death.citizen);
    io.field(death.death_tick);io.field(death.cause);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(death.event_id);io.field(death.event_kind);
#endif
}
inline constexpr std::size_t death_suffix_bytes=9
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +9
#endif
    ;
inline constexpr std::size_t citizen_bytes=8+2+2+6+5+5+2+2+2+1+
    skills::capacity*5+2+4+10+3+2+1+5*8+4+disease_count*5
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    +22
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    +9
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    +8
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    +career::work_time::wire_bytes
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +2+9*8+2+1+1+24+2+8+2*8+2*2+2+3*8+4+24+10
#endif
    ;
}
