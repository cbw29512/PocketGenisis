#pragma once
#include "disease.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "military_service_history.hpp"
#endif
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#include "hazard_fatality_owner.hpp"
#endif
#if defined(PG_LAB_OLD_AGE_THRESHOLD_EXPERIMENT) && !defined(PG_LAB_PRIMITIVE_MORTALITY)
#error "Threshold old-age candidate requires the disposable primitive host profile"
#endif
#if defined(PG_LAB_PRIMITIVE_MORTALITY) && (!defined(PG_DISPOSABLE_SCALE_PROBE) || !defined(PG_ANNUAL_SENESCENCE_PROBE) || defined(PG_NATURAL_BALANCE_LAB_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL))
#error "Primitive mortality selection is confined to the full disposable host profile"
#endif
#if defined(PG_NATURAL_BALANCE_LAB_PROBE)
#if !defined(PG_DISPOSABLE_SCALE_PROBE) || defined(PG_ANNUAL_SENESCENCE_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Natural balance lab mortality requires an isolated disposable host profile"
#endif
#include "natural_balance_mortality.hpp"
#elif defined(PG_ELECROW_GENESIS_TRIAL) || defined(PG_ANNUAL_SENESCENCE_PROBE)
#include "natural_balance_mortality.hpp"
#include "senescence.hpp"
#endif
#ifdef PG_DEPRIVATION_CLOCK_PROBE
#include "deprivation.hpp"
#endif

namespace genesis {
inline void update_health(Citizen& c,bool immortal,unsigned healing_ceiling=100) noexcept {
    if(c.hunger==100||c.thirst==100) {
        if(c.health>(immortal?1:0)) --c.health;
    } else if(c.hunger<=24&&c.thirst<=24&&c.health<std::min(100u,healing_ceiling)&&!is_ill(c)) {
        ++c.health;
    }
}
// Admission reserves archive capacity. No allocation or overwrite on death.
inline void archive_death(World& w,const Citizen& c,DeathCause cause) noexcept {
    w.archive[w.archive_count++]={c,w.tick,cause};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    auto& book=w.archive[w.archive_count-1].citizen.military_service;
    military::service::archive(book,w.tick);
    if(c.military_service.status==military::service::Status::active&&
       book.status==military::service::Status::deceased)
        military::service_history::publish(w.tick,c.id,military::service_history::Kind::exited,
            c.military_service,book);
#endif
}
// Later same-tick death owners must preserve the same archival ordering.
inline void sort_current_deaths(World& w) noexcept {
    auto first=w.archive_count;
    while(first&&w.archive[first-1].death_tick==w.tick)--first;
    std::sort(w.archive.begin()+first,w.archive.begin()+w.archive_count,
        [](const DeathRecord& a,const DeathRecord& b){return a.citizen.id<b.citizen.id;});
}
struct NoRecoveryBonus {
    void operator()(Citizen&) const noexcept {}
};
#if defined(PG_NATURAL_BALANCE_LAB_PROBE) || defined(PG_ELECROW_GENESIS_TRIAL) || defined(PG_ANNUAL_SENESCENCE_PROBE)
// Shared mortality adapter: an operating health/environment owner may supply
// effects for this individual at the birthday. Empty input preserves the
// exact primitive law and isolated RNG domain. No persisted state here.
inline bool natural_old_age(const World& w,const Citizen& c,
        natural_balance_mortality::LongevityEffects effects={}) noexcept {
#ifdef PG_LAB_OLD_AGE_THRESHOLD_EXPERIMENT
    return senescence::threshold_due(w.seed,c,w.tick,effects.gain_years,effects.loss_years);
#else
    return natural_balance_mortality::due(w.seed,c.id,c.birth_tick,w.tick,
        ticks_per_year,natural_balance_mortality::effective_median(effects),c.health!=0,
        static_cast<unsigned>(biological_age_years(c,c.birth_tick)));
#endif
}
#endif
// Keep the legacy rule as the default until a versioned caller explicitly
// supplies a qualified annual mortality policy. The policy may inspect the
// citizen's actual conditions; it must not mutate the world or shared RNG.
struct ExistingOldAge {
    bool operator()(const World& w,const Citizen& c) const noexcept {
#if defined(PG_NATURAL_BALANCE_LAB_PROBE) || defined(PG_ELECROW_GENESIS_TRIAL) || defined(PG_LAB_PRIMITIVE_MORTALITY)
        // Identical primitive baseline until a real per-Pixel source is bound.
        return natural_old_age(w,c);
#elif defined(PG_ANNUAL_SENESCENCE_PROBE)
        return senescence::due(w.seed,c,w.tick);
#else
        return biological_age_years(c,w.tick)>=c.lifespan_years;
#endif
    }
};
// The future wound owner supplies a per-Pixel ceiling derived from its
// outstanding attributed wound loss. The default preserves legacy behavior.
struct UnrestrictedHealing {
    unsigned operator()(const Citizen&) const noexcept {return 100;}
};
template<class Recovery=NoRecoveryBonus,class OldAge=ExistingOldAge,
         class HealingCeiling=UnrestrictedHealing>
inline bool update_mortality(World& w,const Recovery& recovery={},
                             const OldAge& old_age={},bool protect_watchers=false,
                             const DiseaseFatalities* disease_fatalities=nullptr
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
                             ,const hazard_death::HazardFatalities* hazard_fatalities=nullptr
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
                             ,bool late_hazard_only=false
#endif
#endif
                             ,const HealingCeiling& healing_ceiling={}
                             ) noexcept {
    // Validate the actual array and worst-case archive admission before any mutation.
    if(w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       w.descendant_count>w.archive.size()-w.archive_count)return false;
    const auto old_count=std::min(w.descendant_count,w.descendants.size());
    #ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    if(hazard_fatalities&&hazard_fatalities->beyond(w.descendant_count))return false;
    #endif
    // Reject unowned zero-health transitions before this phase mutates
    // health or archives. Slots have not been compacted since disease.
    // An illness flag alone is not proof that disease caused the death.
    for(std::size_t i=0;i<old_count;++i) {
        const auto& c=w.descendants[i];
        const bool disease_recorded=disease_fatalities&&(*disease_fatalities)[i];
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
        const bool hazard_recorded=hazard_fatalities&&hazard_fatalities->has(i);
        if(hazard_recorded&&(disease_recorded||!hazard_fatalities->matches(w,i)))return false;
#else
        constexpr bool hazard_recorded=false;
#endif
        const bool recorded=disease_recorded||hazard_recorded;
        if(recorded!=(c.health==0)||
           (disease_recorded&&!is_ill(c))||
           (recorded&&founder_policy::protected_citizen(c,w.tick,protect_watchers)))
            return false;
    }
    // Apply an optional local recovery benefit only after real natural healing.
    auto heal=[&](Citizen& c,bool immortal) {
        #ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
        if(late_hazard_only)return DeathCause::starvation; // no second healing/deprivation
        #endif
        const auto prior=c.health;
        // A ceiling limits restoration, never inflicts damage. Founders
        // retain their existing healing policy; only mortals carry wounds.
        const unsigned ceiling=immortal?100u:std::min(100u,healing_ceiling(c));
        #ifdef PG_DEPRIVATION_CLOCK_PROBE
        const auto injury=deprivation::update(c,immortal,w.tick,is_ill(c),ceiling);
        #else
        update_health(c,immortal,ceiling);
        const auto injury=c.thirst==100?DeathCause::dehydration:DeathCause::starvation;
        #endif
        // Do not debit a shelter slot when ordinary recovery has already
        // reached the wound ceiling. Existing unrestricted callbacks retain
        // their original invocation behavior at full health.
        if(c.health>prior&&(ceiling==100||c.health<ceiling)) {
            recovery(c);
            if(ceiling<100&&c.health>ceiling)c.health=static_cast<std::uint8_t>(ceiling);
        }
        return injury;
    };
    if(!protect_watchers) for(auto& f:w.founders) heal(f,true);
    std::size_t write=0;
    for(std::size_t i=0;i<old_count;++i) {
        auto& c=w.descendants[i];
        if(founder_policy::protected_citizen(c,w.tick,protect_watchers)) {
            if(write!=i) w.descendants[write]=c;
            ++write;
            continue;
        }
        const bool disease_death=disease_fatalities&&(*disease_fatalities)[i];
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
        const bool hazard_death_recorded=hazard_fatalities&&hazard_fatalities->has(i);
        // matches() has already checked source, identity, tick and zero health.
        const auto injury=hazard_death_recorded?static_cast<DeathCause>(hazard_fatalities->record(i)->cause):
            disease_death?DeathCause::disease:heal(c,false);
#else
        const auto injury=disease_death?DeathCause::disease:heal(c,false);
#endif
        const bool expired=c.health!=0&&
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
            !late_hazard_only&&
#endif
            old_age(w,c);
        if(c.health==0||expired) {
            const auto cause=c.health!=0?DeathCause::old_age:
                injury;
            archive_death(w,c,cause);
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT) && defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
            if(hazard_death_recorded){
                auto& archived=w.archive[w.archive_count-1];
                archived.event_id=hazard_fatalities->record(i)->event_id;
                archived.event_kind=hazard_fatalities->event_kind(i);
            }
#endif
        } else {
            if(write!=i) w.descendants[write]=c;
            ++write;
        }
    }
    for(std::size_t i=write;i<old_count;++i) w.descendants[i]=Citizen{};
    w.descendant_count=write;
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
    if(late_hazard_only)sort_current_deaths(w);
#endif
    return true;
}
} // namespace genesis
