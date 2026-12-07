#pragma once
#include "lab_full_statistics_types.hpp"
#include "../core/integrated_world.hpp"
#include <ostream>

namespace genesis::lab::full_engine {
inline void write_research_header(std::ostream& out) {
    out<<"year,owner,mechanic,tech,level,attempts,configured_ppm,effective_ppm,contributors_year,contributors\n";
}
inline void write_research_rows(std::ostream& out,const integrated::State& state,std::uint64_t year) {
    const auto& knowledge=state.knowledge;
    for(std::uint32_t community=0;community<knowledge.community_count;++community) {
        const auto& record_set=knowledge.communities[community];
        for(unsigned tech=0;tech<record_set.annual.size();++tech) {
            const auto& record=record_set.annual[tech];
            if(!record.attempts&&!record.level&&!record.historical_max)continue;
            out<<year<<','<<record_set.id<<",annual_research,\""<<discovery::rules[tech].name<<"\","
               <<unsigned(record.level)<<','<<record.attempts<<','
               <<record.configured_ppm<<','<<record.effective_ppm<<','
               <<record_set.contributors_year<<','<<record_set.contributors<<'\n';
        }
    }
}
inline void write_csv_header(std::ostream& out) {
    out<<"requested_seed,accepted_seed,admission_attempts,year,tick,status,capacity_limit,cadence,"
         "living,peak,births,deaths,pregnancies,lost_gestations,archive_count,"
         "external_archive_count,resident_archive_count,"
         "starvation,dehydration,old_age,childbirth,disease,parental_childbirth,"
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
         "wildlife_deaths,"
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
         "accident_deaths,violence_deaths,warfare_deaths,disaster_deaths,"
#endif
         "infants,children,adolescents,adults,elders,"
         "active_remaining,history_remaining,gestation_remaining,"
         "food,water,wood,stone,wildlife,fish,"
         "discoveries,research_attempts,research_successes,research_failures,research_abandoned,research_active,research_contributors,"
         "annual_attempts,annual_failures,annual_advances,configured_ppm,effective_ppm,"
         "portable_consumed_food,portable_consumed_water,portable_spoiled_food,"
         "meals,cooking_wood,stored_food,food_deposited,food_withdrawn,food_spoiled,"
         "ecology_food,ecology_water,ecology_meals,ecology_hunted,ecology_predation,"
         "fish_births,fish_deaths,fish_caught,livestock_meat,crop_harvests,"
         "crop_drought_losses,crop_spoilage_losses,hunt_attempts,hunt_successes,"
         "rules_id,mechanic_bits,first_discoveries,upgrades,research_labor_completed,"
         "rediscoveries,losses,teachings,abandoned_labor,material_wood,material_stone,material_food,"
         "research_active_max,research_active_sum,crop_units,dried_units,drying_failed,"
         "fresh_deposited,dried_completed,fresh_spoiled,dried_spoiled,"
         "world_event_roll,world_event_tick,world_event_selected,world_event_outcome,world_event_category,"
         "world_event_enabled,world_event_evaluated,world_event_duration_years,"
         "active_food_percent,active_water_percent,active_wood_percent,active_fish_births_percent,"
         "active_wildlife_births_percent,active_disease_exposure_percent,active_winter_forage_percent,"
         "active_summer_evaporation_percent,active_livestock_births_percent";
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    out<<",created,genesis_count";
#endif
    out<<'\n';
}
inline void write_csv_row(std::ostream& out,const YearRow& row) {
    out<<row.requested_seed<<','<<row.accepted_seed<<','<<row.admission_attempts<<','
       <<row.year<<','<<row.tick<<','<<row.status<<','<<row.capacity_limit<<','<<row.cadence<<','
       <<row.living<<','<<row.peak<<','<<row.births<<','<<row.deaths<<','
       <<row.pregnancies<<','<<row.lost_gestations<<','<<row.archive_count<<','
       <<row.external_archive_count<<','<<row.resident_archive_count<<','
       <<row.starvation<<','<<row.dehydration<<','<<row.old_age<<','<<row.childbirth<<','
       <<row.disease<<','<<row.parental_childbirth<<','
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
       <<row.wildlife_deaths<<','
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
       <<row.accident_deaths<<','<<row.violence_deaths<<','<<row.warfare_deaths<<','<<row.disaster_deaths<<','
#endif
       <<row.infants<<','<<row.children<<','<<row.adolescents<<','<<row.adults<<','<<row.elders<<','
       <<row.active_remaining<<','<<row.history_remaining<<','<<row.gestation_remaining<<','
       <<row.food<<','<<row.water<<','<<row.wood<<','<<row.stone<<','<<row.wildlife<<','<<row.fish<<','
       <<row.discoveries<<','<<row.research_attempts<<','<<row.research_successes<<','
       <<row.research_failures<<','<<row.research_abandoned<<','<<row.research_active<<','
       <<row.research_contributors<<','
       <<row.annual_attempts<<','<<row.annual_failures<<','<<row.annual_advances<<','
       <<row.configured_ppm<<','<<row.effective_ppm<<','
       <<row.portable_consumed_food<<','<<row.portable_consumed_water<<','<<row.portable_spoiled_food<<','
       <<row.meals<<','<<row.cooking_wood<<','<<row.stored_food<<','<<row.food_deposited<<','
       <<row.food_withdrawn<<','<<row.food_spoiled<<','
       <<row.ecology_food<<','<<row.ecology_water<<','<<row.ecology_meals<<','
       <<row.ecology_hunted<<','<<row.ecology_predation<<','
       <<row.fish_births<<','<<row.fish_deaths<<','<<row.fish_caught<<','
       <<row.livestock_meat<<','<<row.crop_harvests<<','
       <<row.crop_drought_losses<<','<<row.crop_spoilage_losses<<','
       <<row.hunt_attempts<<','<<row.hunt_successes<<','
       <<row.rules_id<<','<<row.mechanic_bits<<','
       <<row.first_discoveries<<','<<row.upgrades<<','<<row.research_labor_completed<<','
       <<row.rediscoveries<<','<<row.losses<<','<<row.teachings<<','<<row.abandoned_labor<<','
       <<row.material_wood<<','<<row.material_stone<<','<<row.material_food<<','
       <<row.research_active_max<<','<<row.research_active_sum<<','
       <<row.crop_units<<','<<row.dried_units<<','<<row.drying_failed<<','
       <<row.fresh_deposited<<','<<row.dried_completed<<','
       <<row.fresh_spoiled<<','<<row.dried_spoiled<<','
       <<row.world_event_roll<<','<<row.world_event_tick<<','
       <<(row.world_event_selected?row.world_event_selected:"")<<','
       <<(row.world_event_outcome?row.world_event_outcome:"")<<','
       <<(row.world_event_category?row.world_event_category:"")<<','
       <<(row.world_event_enabled?1:0)<<','<<(row.world_event_evaluated?1:0)<<','
       <<row.world_event_duration_years<<','
       <<row.world_event_food_percent<<','<<row.world_event_water_percent<<','
       <<row.world_event_wood_percent<<','<<row.world_event_fish_percent<<','
       <<row.world_event_wildlife_percent<<','<<row.world_event_disease_percent<<','
       <<row.world_event_winter_percent<<','<<row.world_event_summer_percent<<','
       <<row.world_event_livestock_percent;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    out<<','<<row.created<<','<<row.genesis_count;
#endif
    out<<'\n';
}
}
