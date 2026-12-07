#pragma once
#include "disease.hpp"
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#include "hazard_fatality_owner.hpp"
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
inline void update_health(Citizen& c,bool immortal) noexcept {
    if(c.hunger==100||c.thirst==100) {
        if(c.health>(immortal?1:0)) --c.health;
    } else if(c.hunger<=24&&c.thirst<=24&&c.health<100&&!is_ill(c)) {
        ++c.health;
    }
}
// Admission reserves archive capacity. No allocation or overwrite on death.
inline void archive_death(World& w,const Citizen& c,DeathCause cause) noexcept {
    w.archive[w.archive_count++]={c,w.tick,cause};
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
// Keep the legacy rule as the default until a versioned caller explicitly
// supplies a qualified annual mortality policy. The policy may inspect the
// citizen's actual conditions; it must not mutate the world or shared RNG.
struct ExistingOldAge {
    bool operator()(const World& w,const Citizen& c) const noexcept {
#if defined(PG_NATURAL_BALANCE_LAB_PROBE)
        // Provisional primitive biological median, NOT life expectancy at birth.
        // Keep every other hazard identical in the matched full-world trial.
        
        return natural_balance_mortality::due(w.seed,c.id,c.birth_tick,w.tick,
            ticks_per_year,natural_balance_mortality::primitive_lab_median,c.health!=0,
            static_cast<unsigned>(biological_age_years(c,c.birth_tick)));
#elif defined(PG_ELECROW_GENESIS_TRIAL)
        // Match the Garden primitive baseline in the disposable device trial.
        return natural_balance_mortality::due(w.seed,c.id,c.birth_tick,w.tick,
            ticks_per_year,natural_balance_mortality::primitive_lab_median,c.health!=0,
            static_cast<unsigned>(biological_age_years(c,c.birth_tick)));
#elif defined(PG_LAB_PRIMITIVE_MORTALITY)
        // Same conditional birthday curve as the Garden and device trial.
        // Until a real local longevity capability is bound, use the
        // provisional primitive biological median, not a global era bonus.
        return natural_balance_mortality::due(w.seed,c.id,c.birth_tick,w.tick,
            ticks_per_year,natural_balance_mortality::primitive_lab_median,c.health!=0,
            static_cast<unsigned>(biological_age_years(c,c.birth_tick)));
#elif defined(PG_ANNUAL_SENESCENCE_PROBE)
        return senescence::due(w.seed,c,w.tick);
#else
        return biological_age_years(c,w.tick)>=c.lifespan_years;
#endif
    }
};
template<class Recovery=NoRecoveryBonus,class OldAge=ExistingOldAge>
inline bool update_mortality(World& w,const Recovery& recovery={},
                             const OldAge& old_age={},bool protect_watchers=false,
                             const DiseaseFatalities* disease_fatalities=nullptr
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
                             ,const hazard_death::HazardFatalities* hazard_fatalities=nullptr
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
                             ,bool late_hazard_only=false
#endif
#endif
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
        #ifdef PG_DEPRIVATION_CLOCK_PROBE
        const auto injury=deprivation::update(c,immortal,w.tick,is_ill(c));
        #else
        update_health(c,immortal);
        const auto injury=c.thirst==100?DeathCause::dehydration:DeathCause::starvation;
        #endif
        if(c.health>prior) recovery(c);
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
