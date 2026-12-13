#pragma once
#include "disease.hpp"

namespace genesis {
// Shared death provenance checks for RAM, archive segments and disk views.
inline bool valid_death_outcome(const DeathRecord& d) noexcept {
    const auto& c=d.citizen;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!valid_death_event(d.cause,d.event_kind,d.event_id))return false;
    const auto& service=c.military_service;
    if(!valid_clothing(c,d.death_tick)||!valid_military_service(c,d.death_tick)||
       !pollution_exposure::valid_at(c,d.death_tick)||!valid_tracking_memory(c,d.death_tick)||
       !military::service::runtime_admitted(service)||
       service.status==military::service::Status::active||
       (service.status==military::service::Status::deceased&&service.ended!=d.death_tick))return false;
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    if(!valid_career_time(c,d.death_tick))return false;
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    if(c.personality_tick>d.death_tick)return false;
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    if(c.last_conception_tick>d.death_tick)return false;
#endif
    if(c.id<3||d.death_tick<c.birth_tick||
       static_cast<unsigned>(d.cause)<1||
       static_cast<unsigned>(d.cause)>death_cause_count||
       (d.cause==DeathCause::old_age?c.health==0:c.health!=0)) return false;
    if(d.cause==DeathCause::disease&&!is_ill(c)) return false;
    if((d.cause==DeathCause::childbirth)!=(c.birth_outcome==BirthOutcome::fatal)) return false;
    if(d.cause==DeathCause::childbirth&&d.death_tick!=c.birth_tick) return false;
    // The abstract parent model has no sex/gestational-parent field.
    if(d.cause==DeathCause::parental_childbirth&&
       life_stage(c,d.death_tick)<LifeStage::adult) return false;
    return true;
}
} // namespace genesis
