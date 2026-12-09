#pragma once
#include "lab_spectrum_catalog.hpp"
#include "../core/exceptional_fall.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/spectrum_disaster.hpp"
#endif
#include <stdexcept>
#include <limits>

namespace genesis::lab::full_engine {
inline void write_spectrum_event_header(std::ostream& out) {
    out<<"year,tick,face,title,band,conditional_face,severity,family,status,"
         "effect_policy_version,duration_years,expires_tick,food_percent,"
         "water_percent,wood_percent,fish_births_percent,wild_births_percent,"
         "disease_exposure_percent,winter_forage_percent,summer_evaporation_percent,"
         "livestock_births_percent"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
         ",severity_face"
#endif
         "\n";
}
inline const char* spectrum_event_status(event_spectrum::Effect effect) noexcept {
    using E=event_spectrum::Effect;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(effect==E::catastrophic_show)return "catastrophic_show";
#endif
    return effect==E::reserved?"reserved_no_effect":effect==E::neutral?"neutral":"mapped_rate";
}
// Write a single evaluated proposal at its exact execution tick. A mapped
// rate is an opportunity for a real producer, not evidence of actual yield.
inline bool write_spectrum_event(std::ostream& out,const World& world,
                                 const exceptional::State& falls) {
    const auto& event=falls.scheduled;
    if(!event.year||event.tick!=world.tick||falls.evaluated_year!=event.year)return false;
    if(!annual_world::matches_seed(event,world.seed,world.tick))
        throw std::runtime_error("spectrum event evidence has invalid schedule");
    const auto p=event_spectrum::schedule(world.seed,event.year);
    const auto m=event_spectrum::modifier(p);
    const auto duration=std::uint64_t(m.duration_years)*ticks_per_year;
    if(duration>std::numeric_limits<std::uint64_t>::max()-p.tick)
        throw std::runtime_error("spectrum event expiry overflow");
    out<<p.year<<','<<p.tick<<','<<p.face<<',';
    spectrum_csv_text(out,event_spectrum::title(p.face));
    out<<','<<spectrum_band_name(p.band)<<','<<p.conditional_face<<','
       <<unsigned(p.severity)<<','<<unsigned(p.family)<<','
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
       <<(spectrum_disaster::admitted(p)?"mapped_disaster":
          spectrum_impact::admitted(p)?"mapped_stock":spectrum_event_status(m.effect))
#else
       <<spectrum_event_status(m.effect)
#endif
       <<','<<event_spectrum::rules_version<<','<<m.duration_years<<','
       <<(duration?p.tick+duration:0)<<','<<m.rates.food<<','<<m.rates.water<<','
       <<m.rates.wood<<','<<m.rates.fish_births<<','<<m.rates.wild_births<<','
       <<m.rates.disease_exposure<<','<<m.rates.winter_forage<<','
       <<m.rates.summer_evaporation<<','<<m.rates.livestock_births
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
       <<','<<p.severity_face
#endif
       <<'\n';
    return true;
}
}
