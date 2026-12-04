#pragma once
#include "lab_full_statistics_types.hpp"
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
#include "lab_spectrum_catalog.hpp"
#endif
#include <ostream>

namespace genesis::lab::full_engine {
inline void write_event_catalog(std::ostream& out) {
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
    write_spectrum_catalog(out,true);
#else
    out<<"record_type,id,faces,probability_ppm,category,enabled,effective_id,effective_category,duration_years,food_percent,water_percent,wood_percent,fish_births_percent,wild_births_percent,disease_exposure_percent,winter_forage_percent,summer_evaporation_percent,livestock_births_percent\n";
    unsigned first_face=0;
    for(const auto& selected:annual_world::catalog) {
        const auto& effective=annual_world::effective(first_face);
        out<<"event,"<<selected.id<<','<<selected.faces<<','<<selected.faces*1000u<<','
           <<event_category_name(selected.category)<<','<<(selected.enabled?1:0)<<','
           <<effective.id<<','<<event_category_name(effective.category)<<','
           <<effective.duration_years<<','<<effective.food<<','<<effective.water<<','
           <<effective.wood<<','<<effective.fish_births<<','<<effective.wild_births<<','
           <<effective.disease_exposure<<','<<effective.winter_forage<<','
           <<effective.summer_evaporation<<','<<effective.livestock_births<<'\n';
        first_face+=selected.faces;
    }
    constexpr std::array<annual_world::Category,5> categories{{
        annual_world::Category::normal,annual_world::Category::favorable,
        annual_world::Category::unfavorable,annual_world::Category::neutral,
        annual_world::Category::exceptional}};
    for(const auto category:categories) {
        unsigned faces=0;
        for(unsigned roll=0;roll<annual_world::faces;++roll)
            if(annual_world::effective(roll).category==category)++faces;
        out<<"effective_category,"<<event_category_name(category)<<','<<faces<<','
           <<faces*1000u<<','<<event_category_name(category)<<",1,,,,,,,,,,,,\n";
    }
#endif
}

inline void write_accounting_gaps(std::ostream& out) {
    out<<"category,reason\n"
         "benefit_fire,cold-exposure hazard is absent; deprivation injures hunger and thirst and does not read a hearth\n"
         "benefit_stone_tools,tool work is deterministic throughput; it does not roll success and does not scale with level\n"
         "benefit_shelter,occupant recovery and fabric wear are deterministic; no exposure-risk roll exists\n"
         "benefit_cooking,a meal is a fuel and hunger transaction; disease has no foodborne roll\n"
         "benefit_food_storage,stored food expires on its deadline; spoilage is not a roll\n"
         "benefit_farming,planting tending and harvest always complete; yield is a formula\n"
         "benefit_irrigation,delivered water is a counted transfer; drought is an elapsed dry timer\n"
         "benefit_husbandry,herd births equal feed that remains after the adults eat; no reproductive roll\n"
         "benefit_soil_amendment,poor soil changes the yield formula; there is no crop-failure roll\n"
         "benefit_heat_drying,dried stock uses a longer deadline; spoilage and a full store are not rolls\n"
         "other_mechanic_probability,only annual_research stores configured_ppm and effective_ppm\n";
}
}
