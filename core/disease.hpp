#pragma once
#include "injury.hpp"
#include "probability.hpp"
#include "disease_introduction_policy.hpp"
#include "world.hpp"
#include "founder_policy.hpp"
#include "crowding.hpp"
#include "spatial_lookup.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "pollution_exposure.hpp"
#include "disease_magnitude.hpp"
#include "annual_disease.hpp"
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
#include "water_treatment.hpp"
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#include "annual_world_policy.hpp"
#endif
#include <algorithm>
#include <bitset>
#include <cstdlib>

namespace genesis {
// Stable diagnostic categories; no additional simulation draws.
enum class DiseaseRollKind { introduction_gate, introduction_exposure, contact_exposure, recovery_immunity, pollution_exposure
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,annual_exposure
#endif
};
#ifdef PG_LAB_DISEASE_EVIDENCE
// Lab-only observer: no saved state, new RNG, or decisions. The consumer
// must not throw, allocate or modify the world inside the disease phase.
enum class DiseaseEventKind { introduction, transmission, recovery, fatal, immunity_expired
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,damage,annual_candidate
#endif
};
struct DiseaseEvent {
    std::uint64_t tick,id;
    std::size_t strain;
    DiseaseEventKind kind;
    std::uint16_t x,y,immunity;
    unsigned contacts,health;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint64_t onset{};
    unsigned severity{},before{},hunger{},thirst{};
    // Candidate-only snapshot of actual post-ordinary disease state.
    unsigned candidate_illness{},candidate_resistance{};
#endif
};
using DiseaseSink=void(*)(void*,const DiseaseEvent&) noexcept;
inline DiseaseSink disease_sink=nullptr;
inline void* disease_sink_context=nullptr;
// One record for each actual probability draw, including failures. Gate id 0
// means no citizen has yet been selected. Chance is in ten-thousandths.
enum class DiseaseSkipReason { none, protected_citizen, dead, immune, already_ill };
struct DiseaseRollEvidence {
    std::uint64_t tick,id;
    std::size_t strain;
    DiseaseRollKind kind;
    unsigned chance;
    bool success;
    // A selected but inadmissible citizen is not a probability draw.
    DiseaseSkipReason skip{DiseaseSkipReason::none};
    unsigned base_chance{},modifier_percent{100};
    // Zero-based result of the existing draw; sentinel for a skipped opportunity.
    unsigned roll{disease_introduction::faces};
    unsigned prevention_faces{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    pollution_exposure::Drink drink{};
    unsigned resistance{};
#endif
};
using DiseaseRollSink=void(*)(void*,const DiseaseRollEvidence&) noexcept;
inline DiseaseRollSink disease_roll_sink=nullptr;
inline void* disease_roll_sink_context=nullptr;
inline void observe_disease(const World& w,const Citizen& c,std::size_t strain,
                            DiseaseEventKind kind,unsigned contacts=0) noexcept {
    if(disease_sink)disease_sink(disease_sink_context,{w.tick,c.id,strain,kind,
        c.x,c.y,c.diseases[strain].immunity,contacts,c.health
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,(kind==DiseaseEventKind::introduction||kind==DiseaseEventKind::transmission)?w.tick:0,
        (kind==DiseaseEventKind::introduction||kind==DiseaseEventKind::transmission)?
            disease_magnitude::severity(w.seed,c.id,unsigned(strain),w.tick):0
#endif
        });
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline void observe_disease_damage(const World& w,const Citizen& c,std::size_t strain,
        std::uint64_t onset,unsigned severity,unsigned before) noexcept {
    if(disease_sink)disease_sink(disease_sink_context,{w.tick,c.id,strain,DiseaseEventKind::damage,
        c.x,c.y,c.diseases[strain].immunity,0,c.health,onset,severity,before,c.hunger,c.thirst});
}
#endif
#endif
// Fictional, simulation-only catalog. Durations are 60-tick pulses.
struct DiseaseRule { unsigned duration, immunity, damage; };
inline constexpr std::array<DiseaseRule,disease_count> disease_rules{{{6,720,8},{10,2160,12}}};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Stable, fictional MVP strain registry. Contact applies to both; the
// environmental water route belongs only to the existing strain zero.
// New families require their own qualified route and calibration.
inline constexpr unsigned disease_episode_version=3;
inline constexpr std::array<const char*,disease_count> disease_names{{"Water-associated strain","Contact-associated strain"}};
static_assert(disease_count==2&&pollution_exposure::strain==0);
#endif
inline bool valid_diseases(const Citizen& c) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!pollution_exposure::valid_pending(c))return false;
#endif
    for(std::size_t k=0;k<disease_count;++k) {
        const auto& d=c.diseases[k];const auto& r=disease_rules[k];
        if(d.resistance>100||d.illness>r.duration||d.immunity>r.immunity||
           (d.illness&&d.immunity)) return false;
    }
    return true;
}
inline bool is_ill(const Citizen& c) noexcept {
    for(const auto& d:c.diseases) if(d.illness) return true;
    return false;
}
inline void inherit_resistance(World& w,Citizen& child,const Citizen& a,const Citizen& b) noexcept {
    for(std::size_t k=0;k<disease_count;++k) {
        std::uint32_t roll{};w.streams[immunity_traits].bounded(21,roll);
        const int mean=(a.diseases[k].resistance+b.diseases[k].resistance)/2;
        child.diseases[k].resistance=static_cast<std::uint8_t>(std::clamp(mean+int(roll)-10,0,100));
    }
}
inline unsigned exposure_risk(unsigned contacts,unsigned resistance) noexcept {
    return std::min(6000u,2000u*contacts)*(200u-resistance)/200u;
}
inline Citizen& disease_citizen(World& w,std::size_t i) noexcept {
    return i<2?w.founders[i]:w.descendants[i-2];
}
inline bool disease_roll(World& w,unsigned chance,unsigned* observed=nullptr) noexcept {
    std::uint32_t roll{};w.streams[disease_events].bounded(disease_introduction::faces,roll);
    if(observed)*observed=roll;
    // Legacy out-of-range thresholds were certain success; retain saturation.
    return probability::succeeds_on<disease_introduction::faces>(roll,
        std::min(chance,disease_introduction::faces));
}
inline bool observed_disease_roll(World& w,unsigned chance,DiseaseRollKind kind,
                                  std::size_t strain,std::uint64_t id=0,
                                  unsigned modifier_percent=100,unsigned prevention_faces=0
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                                  ,pollution_exposure::Drink drink={},unsigned resistance=0
#endif
                                  ) noexcept {
    // Apply one relative modifier to the existing eligible draw. No new
    // disease opportunity, forced recovery or artificial infection.
    const auto modified=modifier_percent==100?chance:
        static_cast<unsigned>(std::min<std::uint64_t>(10000,std::uint64_t(chance)*modifier_percent/100));
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto effective=probability::prevention_adjusted(modified,prevention_faces);
#else
    const auto effective=modified-std::min(modified,prevention_faces);
#endif
    unsigned roll{};
    const bool success=disease_roll(w,effective,&roll);
#ifdef PG_LAB_DISEASE_EVIDENCE
    if(disease_roll_sink)disease_roll_sink(disease_roll_sink_context,{w.tick,id,strain,kind,effective,success,DiseaseSkipReason::none,chance,modifier_percent,roll,prevention_faces
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,drink,resistance
#endif
        });
#else
    (void)kind;(void)strain;(void)id;
#endif
    return success;
}
// Transient per-tick proof indexed by stable live slot; never persisted.
// Only the authoritative disease damage transaction may mark a fatality.
using DiseaseFatalities = std::bitset<descendant_capacity>;
inline bool advance_diseases(World& w,bool protect_watchers=false,
                             DiseaseFatalities* fatalities=nullptr
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                             ,const founder_policy::Sanctuary* sanctuary=nullptr
#endif
                             ) noexcept {
    if(fatalities) fatalities->reset();
    if(w.tick%60) return true;
    const auto n=w.descendant_count+2;
    // Snapshot every strain and the alive population before any damage or
    // recovery. Counts preserve contacts with citizens who die during this pulse.
    detail::TileCounts alive{};
    std::array<detail::TileCounts,disease_count> infectious{};
    std::array<bool,disease_count> has_immunity{};
    for(std::size_t i=protect_watchers?2:0;i<n;++i) {
        const auto& c=disease_citizen(w,i);
        if(!c.health||founder_policy::protected_citizen(c,w.tick,protect_watchers)) continue;
        alive.add(c);
        for(std::size_t k=0;k<disease_count;++k){
            if(c.diseases[k].illness) infectious[k].add(c);
            has_immunity[k]=has_immunity[k]||c.diseases[k].immunity!=0;
        }
    }
    bool has_any=false;
    for(auto& source:infectious) {
        if(source.count) {source.sort();has_any=true;}
    }
    if(has_any) alive.sort();
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    // Derive once per relevant pulse, not per citizen or strain. Normal
    // pulses with no infectious source or introduction opportunity skip it.
    const auto exposure_percent=has_any||disease_introduction::opportunity(w.tick)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ||pollution_exposure::present(w)
#endif
        ?
        annual_policy::rates_at(w.seed,w.tick).disease_exposure:100u;
#else
    constexpr unsigned exposure_percent=100;
#endif
    for(std::size_t k=0;k<disease_count;++k) {
        const auto& rule=disease_rules[k];
        const bool has_source=infectious[k].count!=0;
        bool any=false;
        // With no infectious source or expiring immunity, the entire
        // per-citizen pass is a no-op. Environmental admission still runs
        // below with the same draw order, even for a completely idle strain.
        if(has_source||has_immunity[k]
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||(k==pollution_exposure::strain&&pollution_exposure::present(w))
#endif
           ) for(std::size_t i=protect_watchers?2:0;i<n;++i) {
            auto& c=disease_citizen(w,i);auto& d=c.diseases[k];
            if(!c.health||founder_policy::protected_citizen(c,w.tick,protect_watchers)) continue;
            if(d.illness) {
                unsigned base=rule.damage;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                std::uint64_t onset{};
                if(!disease_magnitude::onset_at(w.tick,rule.duration,d.illness,onset))return false;
                const auto severity=disease_magnitude::severity(w.seed,c.id,unsigned(k),onset);
                base=disease_magnitude::pulse_damage(base,severity);
                if(!base)return false;
#endif
                const auto hit=injury::resolve({injury::Source::disease,c.health,
                    stressed_disease_damage(base,c.hunger,c.thirst),i<2,false});
                c.health=static_cast<std::uint8_t>(hit.health_after);
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT) && defined(PG_LAB_DISEASE_EVIDENCE)
                observe_disease_damage(w,c,k,onset,severity,hit.health_before);
#endif
                // Preserve infection provenance at a fatal pulse.
                if(!c.health) {
                    if(fatalities&&i>=2) fatalities->set(i-2);
#ifdef PG_LAB_DISEASE_EVIDENCE
                    observe_disease(w,c,k,DiseaseEventKind::fatal);
#endif
                    continue;
                }
                if(--d.illness==0) {
                    if(observed_disease_roll(w,7500,DiseaseRollKind::recovery_immunity,k,c.id)) d.immunity=static_cast<std::uint16_t>(rule.immunity);
#ifdef PG_LAB_DISEASE_EVIDENCE
                    observe_disease(w,c,k,DiseaseEventKind::recovery);
#endif
                }
            } else if(d.immunity) {
                --d.immunity;
#ifdef PG_LAB_DISEASE_EVIDENCE
                if(!d.immunity)observe_disease(w,c,k,DiseaseEventKind::immunity_expired);
#endif
            } else {
                // Susceptible citizen was alive at snapshot and is not a
                // source for this strain. Exclude only itself from neighbors.
                const auto contacts=has_source?infectious[k].nearby(c,1):0u;
                // Without infectious contacts, crowding cannot change the
                // result and the original branch consumes no RNG draw.
                if(contacts) {
                    const auto neighbors=alive.nearby(c,1)-1;
                    if(observed_disease_roll(w,crowded_exposure(exposure_risk(contacts,d.resistance),neighbors),
                                             DiseaseRollKind::contact_exposure,k,c.id,exposure_percent)) {
                        d.illness=static_cast<std::uint16_t>(rule.duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                        observe_disease(w,c,k,DiseaseEventKind::transmission,contacts);
#endif
                    }
                }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                // A contaminated drink is one abstract environmental source,
                // not a concentration or a second roll after contact.
                // Reuse the existing single-source exposure risk and paid
                // prevention; no new probability coefficient.
                else if(k==pollution_exposure::strain){
                    const auto drink=pollution_exposure::get(w,i,c);
                    if(drink.actor&&observed_disease_roll(w,exposure_risk(1,d.resistance),
                        DiseaseRollKind::pollution_exposure,k,c.id,exposure_percent,
                        drink.prevention,drink,d.resistance)){
                        d.illness=static_cast<std::uint16_t>(rule.duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                        observe_disease(w,c,k,DiseaseEventKind::introduction);
#endif
                    }
                }
#endif
            }
            any=any||d.illness!=0;
        }
        // Independent low-frequency environmental introduction, not a forced outbreak.
        if(!any&&(!protect_watchers||n>2)&&disease_introduction::opportunity(w.tick)&&observed_disease_roll(w,disease_introduction::winning_faces,DiseaseRollKind::introduction_gate,k)) {
            std::uint32_t selected{};w.streams[disease_events].bounded(static_cast<std::uint32_t>(n-(protect_watchers?2:0)),selected);
            if(protect_watchers) selected+=2;
            auto& c=disease_citizen(w,selected);auto& d=c.diseases[k];
            const bool protected_target=founder_policy::protected_citizen(c,w.tick,protect_watchers);
#ifdef PG_LAB_DISEASE_EVIDENCE
            // Log the rejection at the actual selection point, not an invented roll.
            const auto skip=protected_target?DiseaseSkipReason::protected_citizen:
                !c.health?DiseaseSkipReason::dead:d.immunity?DiseaseSkipReason::immune:
                d.illness?DiseaseSkipReason::already_ill:DiseaseSkipReason::none;
            if(skip!=DiseaseSkipReason::none&&disease_roll_sink)
                disease_roll_sink(disease_roll_sink_context,{w.tick,c.id,k,
                    DiseaseRollKind::introduction_exposure,0,false,skip});
#endif
            if(!protected_target&&c.health&&!d.immunity&&!d.illness&&observed_disease_roll(w,exposure_risk(1,d.resistance),
                  DiseaseRollKind::introduction_exposure,k,c.id,exposure_percent
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
                  ,water_treatment::reduction(w,selected,k)
#endif
                  )) {
                d.illness=static_cast<std::uint16_t>(rule.duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                observe_disease(w,c,k,DiseaseEventKind::introduction);
#endif
            }
        }
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // After ordinary contact/recovery: no second onset for an already
    // infected Pixel. A show-only proposal never enters this owner.
    const auto outbreak=annual_disease::due(w.seed,w.tick);
    if(annual_disease::admitted(outbreak)){
        const auto k=annual_disease::strain(outbreak);
        const auto eligible=[&](const Citizen& c) noexcept {
            return c.id>=3&&c.health&&!c.diseases[k].illness&&!c.diseases[k].immunity&&
                !founder_policy::protected_citizen(c,w.tick,protect_watchers)&&
                !(sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y));
        };
#ifdef PG_LAB_DISEASE_EVIDENCE
        // Record the complete mortal roster before any new annual cases.
        // Include dead/ineligible slots; replay derives eligibility from
        // lifecycle, position, immunity, and existing illness history.
        if(disease_sink)for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& c=w.descendants[i];const auto& state=c.diseases[k];
            disease_sink(disease_sink_context,{w.tick,c.id,k,DiseaseEventKind::annual_candidate,
                c.x,c.y,state.immunity,0,c.health,0,0,0,0,0,state.illness,state.resistance});
        }
#endif
        std::uint64_t selected=0,best=0;
        if(unsigned(outbreak.severity)==1){
            // One seeded susceptible candidate at minimum magnitude,
            // not an automatic infection or artificial immunity grant.
            for(std::size_t i=0;i<w.descendant_count;++i){
                const auto& c=w.descendants[i];if(!eligible(c))continue;
                const auto rank=annual_disease::rank(w.seed,outbreak.year,c.id);
                if(!selected||rank<best){selected=c.id;best=rank;}
            }
        }
        for(std::size_t i=0;i<w.descendant_count;++i){
            auto& c=w.descendants[i];if(!eligible(c))continue;
            if(unsigned(outbreak.severity)==1&&c.id!=selected)continue;
            auto& state=c.diseases[k];
            if(observed_disease_roll(w,exposure_risk(1,state.resistance),
                  DiseaseRollKind::annual_exposure,k,c.id,annual_disease::modifier(outbreak),
                  0,{},state.resistance)){
                state.illness=static_cast<std::uint16_t>(disease_rules[k].duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                observe_disease(w,c,k,DiseaseEventKind::introduction);
#endif
            }
        }
    }
    pollution_exposure::finish(w);
#endif
    return true;
}
} // namespace genesis
