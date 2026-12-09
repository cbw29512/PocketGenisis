#pragma once
#include "../core/world_event_spectrum_cache.hpp"
#include <ostream>
#include <string_view>

namespace genesis::lab::full_engine {
// Separate immutable proposal catalog. Never confuse this evidence with
// the active legacy event catalog, or treat a mapped modifier as executed.
inline const char* spectrum_band_name(event_spectrum::Band band) noexcept {
    using B=event_spectrum::Band;
    switch(band) {
    case B::catastrophic:return "catastrophic";
    case B::adverse:return "adverse";
    case B::neutral:return "neutral";
    case B::favorable:return "favorable";
    case B::extraordinary:return "extraordinary";
    default:return "invalid";
    }
}
inline void spectrum_csv_text(std::ostream& out,std::string_view value) {
    out<<'"';
    for(const char c:value){if(c=='"')out<<'"';out<<c;}
    out<<'"';
}
inline void write_spectrum_catalog(std::ostream& out,bool active_policy=false) {
    using E=event_spectrum::Effect;
    out<<"catalog_version,face,title,band,probability_ppm,proposal_status,active_in_engine,"
         "candidate_duration_years,food_percent,water_percent,wood_percent,fish_births_percent,"
         "wild_births_percent,disease_exposure_percent,winter_forage_percent,"
         "summer_evaporation_percent,livestock_births_percent,effect_policy_version\n";
    for(unsigned face=1;face<=1000;++face) {
        const auto m=event_spectrum::modifier(face);
        bool mapped=m.effect!=E::reserved;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // These actual owners do not expose continuous rates. Their
        // catalog admission is distinct from a confirmed event outcome.
        mapped=mapped||face==1||face==4||face==5||face==8;
#endif
        out<<event_spectrum::title_catalog_version<<','<<face<<',';
        spectrum_csv_text(out,event_spectrum::title(face));
        out<<','<<spectrum_band_name(event_spectrum::band(face))<<",1000,"
           <<(!mapped?"reserved":m.effect==E::neutral?"neutral":"mapped_candidate")
           <<','<<(active_policy&&mapped?1:0)<<','<<m.duration_years<<','<<m.rates.food<<','<<m.rates.water<<','
           <<m.rates.wood<<','<<m.rates.fish_births<<','<<m.rates.wild_births<<','
           <<m.rates.disease_exposure<<','<<m.rates.winter_forage<<','
           <<m.rates.summer_evaporation<<','<<m.rates.livestock_births<<','<<event_spectrum::rules_version<<'\n';
    }
}
}
