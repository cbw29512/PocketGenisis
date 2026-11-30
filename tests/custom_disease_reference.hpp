#pragma once
#include "disease.hpp"
// Test-only frozen disease phase from 604dbe41; never used in production.
namespace genesis {
inline void reference_advance_diseases(World& w) noexcept {
    if(w.tick%60) return;
    const auto n=w.descendant_count+2;
    // Snapshot every strain and the alive population before any damage or
    // recovery. Counts preserve contacts with citizens who die during this pulse.
    detail::TileCounts alive{};
    std::array<detail::TileCounts,disease_count> infectious{};
    for(std::size_t i=0;i<n;++i) {
        const auto& c=disease_citizen(w,i);
        if(!c.health) continue;
        alive.add(c);
        for(std::size_t k=0;k<disease_count;++k)
            if(c.diseases[k].illness) infectious[k].add(c);
    }
    bool has_any=false;
    for(auto& source:infectious) {
        if(source.count) {source.sort();has_any=true;}
    }
    if(has_any) alive.sort();
    for(std::size_t k=0;k<disease_count;++k) {
        const auto& rule=disease_rules[k];
        const bool has_source=infectious[k].count!=0;
        bool any=false;
        for(std::size_t i=0;i<n;++i) {
            auto& c=disease_citizen(w,i);auto& d=c.diseases[k];
            if(!c.health) continue;
            if(d.illness) {
                const int floor=i<2?1:0;
                c.health=static_cast<std::uint8_t>(std::max(floor,int(c.health)-int(stressed_disease_damage(rule.damage,c.hunger,c.thirst))));
                // Preserve infection provenance at a fatal pulse.
                if(!c.health) {
#ifdef PG_LAB_DISEASE_EVIDENCE
                    observe_disease(w,c,k,DiseaseEventKind::fatal);
#endif
                    continue;
                }
                if(--d.illness==0) {
                    if(disease_roll(w,7500)) d.immunity=static_cast<std::uint16_t>(rule.immunity);
#ifdef PG_LAB_DISEASE_EVIDENCE
                    observe_disease(w,c,k,DiseaseEventKind::recovery);
#endif
                }
            } else if(d.immunity) {
                --d.immunity;
#ifdef PG_LAB_DISEASE_EVIDENCE
                if(!d.immunity)observe_disease(w,c,k,DiseaseEventKind::immunity_expired);
#endif
            } else if(has_source) {
                // Susceptible citizen was alive at snapshot and is not a
                // source for this strain. Exclude only itself from neighbors.
                const auto contacts=infectious[k].nearby(c,1);
                // Without infectious contacts, crowding cannot change the
                // result and the original branch consumes no RNG draw.
                if(contacts) {
                    const auto neighbors=alive.nearby(c,1)-1;
                    if(disease_roll(w,crowded_exposure(exposure_risk(contacts,d.resistance),neighbors))) {
                        d.illness=static_cast<std::uint16_t>(rule.duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                        observe_disease(w,c,k,DiseaseEventKind::transmission,contacts);
#endif
                    }
                }
            }
            any=any||d.illness!=0;
        }
        // Independent low-frequency environmental introduction, not a forced outbreak.
        if(!any&&w.tick%3600==0&&disease_roll(w,5)) {
            std::uint32_t selected{};w.streams[disease_events].bounded(static_cast<std::uint32_t>(n),selected);
            auto& c=disease_citizen(w,selected);auto& d=c.diseases[k];
            if(c.health&&!d.immunity&&!d.illness&&disease_roll(w,exposure_risk(1,d.resistance))) {
                d.illness=static_cast<std::uint16_t>(rule.duration);
#ifdef PG_LAB_DISEASE_EVIDENCE
                observe_disease(w,c,k,DiseaseEventKind::introduction);
#endif
            }
        }
    }
}
}
