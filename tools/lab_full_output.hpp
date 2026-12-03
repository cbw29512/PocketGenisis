#pragma once
#include "lab_full_statistics_types.hpp"
#include "../core/integrated_world.hpp"
#include <ostream>
#include <string>

namespace genesis::lab::full_engine {
inline const char* event_category_name(annual_world::Category category) noexcept {
    switch(category){
    case annual_world::Category::normal:return "normal";
    case annual_world::Category::favorable:return "favorable";
    case annual_world::Category::unfavorable:return "unfavorable";
    case annual_world::Category::neutral:return "neutral";
    case annual_world::Category::exceptional:return "exceptional";
    }
    return "invalid";
}
inline void write_event_catalog(std::ostream& out) {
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
}

inline void write_research_header(std::ostream& out) {
    out<<"year,owner,mechanic,tech,level,attempts,configured_ppm,effective_ppm,contributors_year,contributors\n";
}
inline void write_research_rows(std::ostream& out,const integrated::State& state,std::uint64_t year) {
    const auto& knowledge=state.knowledge;
    for(std::uint32_t community=0;community<knowledge.community_count;++community) {
        const auto& record_set=knowledge.communities[community];
        for(unsigned tech=0;tech<record_set.annual.size();++tech) {
            const auto& record=record_set.annual[tech];
            if(!record.attempts&&!record.level&&!record.historical_max) continue;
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
         "starvation,dehydration,old_age,childbirth,disease,parental_childbirth,"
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
         "active_summer_evaporation_percent,active_livestock_births_percent\n";
}

inline void write_csv_row(std::ostream& out,const YearRow& row) {
    out<<row.requested_seed<<','<<row.accepted_seed<<','<<row.admission_attempts<<','
       <<row.year<<','<<row.tick<<','
       <<row.status<<','<<row.capacity_limit<<','<<row.cadence<<','
       <<row.living<<','<<row.peak<<','<<row.births<<','<<row.deaths<<','
       <<row.pregnancies<<','<<row.lost_gestations<<','<<row.archive_count<<','
       <<row.starvation<<','<<row.dehydration<<','<<row.old_age<<','<<row.childbirth<<','
       <<row.disease<<','<<row.parental_childbirth<<','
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
       <<row.world_event_livestock_percent<<'\n';
}

inline void write_json_row(std::ostream& out,const YearRow& row) {
    out<<"{\"requested_seed\":"<<row.requested_seed
       <<",\"accepted_seed\":"<<row.accepted_seed
       <<",\"admission_attempts\":"<<row.admission_attempts
       <<",\"year\":"<<row.year
       <<",\"tick\":"<<row.tick
       <<",\"status\":\""<<row.status<<"\""
       <<",\"capacity_limit\":\""<<row.capacity_limit<<"\""
       <<",\"cadence\":"<<row.cadence
       <<",\"living\":"<<row.living
       <<",\"peak\":"<<row.peak
       <<",\"births\":"<<row.births
       <<",\"deaths\":"<<row.deaths
       <<",\"pregnancies\":"<<row.pregnancies
       <<",\"lost_gestations\":"<<row.lost_gestations
       <<",\"archive_count\":"<<row.archive_count
       <<",\"starvation\":"<<row.starvation
       <<",\"dehydration\":"<<row.dehydration
       <<",\"old_age\":"<<row.old_age
       <<",\"childbirth\":"<<row.childbirth
       <<",\"disease\":"<<row.disease
       <<",\"parental_childbirth\":"<<row.parental_childbirth
       <<",\"infants\":"<<row.infants
       <<",\"children\":"<<row.children
       <<",\"adolescents\":"<<row.adolescents
       <<",\"adults\":"<<row.adults
       <<",\"elders\":"<<row.elders
       <<",\"active_remaining\":"<<row.active_remaining
       <<",\"history_remaining\":"<<row.history_remaining
       <<",\"gestation_remaining\":"<<row.gestation_remaining
       <<",\"food\":"<<row.food
       <<",\"water\":"<<row.water
       <<",\"wood\":"<<row.wood
       <<",\"stone\":"<<row.stone
       <<",\"wildlife\":"<<row.wildlife
       <<",\"fish\":"<<row.fish
       <<",\"discoveries\":"<<row.discoveries
       <<",\"research_attempts\":"<<row.research_attempts
       <<",\"research_successes\":"<<row.research_successes
       <<",\"research_failures\":"<<row.research_failures
       <<",\"research_abandoned\":"<<row.research_abandoned
       <<",\"research_active\":"<<row.research_active
       <<",\"research_contributors\":"<<row.research_contributors
       <<",\"annual_attempts\":"<<row.annual_attempts
       <<",\"annual_failures\":"<<row.annual_failures
       <<",\"annual_advances\":"<<row.annual_advances
       <<",\"configured_ppm\":"<<row.configured_ppm
       <<",\"effective_ppm\":"<<row.effective_ppm
       <<",\"portable_consumed_food\":"<<row.portable_consumed_food
       <<",\"portable_consumed_water\":"<<row.portable_consumed_water
       <<",\"portable_spoiled_food\":"<<row.portable_spoiled_food
       <<",\"meals\":"<<row.meals
       <<",\"cooking_wood\":"<<row.cooking_wood
       <<",\"stored_food\":"<<row.stored_food
       <<",\"food_deposited\":"<<row.food_deposited
       <<",\"food_withdrawn\":"<<row.food_withdrawn
       <<",\"food_spoiled\":"<<row.food_spoiled
       <<",\"ecology_food\":"<<row.ecology_food
       <<",\"ecology_water\":"<<row.ecology_water
       <<",\"ecology_meals\":"<<row.ecology_meals
       <<",\"ecology_hunted\":"<<row.ecology_hunted
       <<",\"ecology_predation\":"<<row.ecology_predation
       <<",\"fish_births\":"<<row.fish_births
       <<",\"fish_deaths\":"<<row.fish_deaths
       <<",\"fish_caught\":"<<row.fish_caught
       <<",\"livestock_meat\":"<<row.livestock_meat
       <<",\"crop_harvests\":"<<row.crop_harvests
       <<",\"crop_drought_losses\":"<<row.crop_drought_losses
       <<",\"crop_spoilage_losses\":"<<row.crop_spoilage_losses
       <<",\"hunt_attempts\":"<<row.hunt_attempts
       <<",\"hunt_successes\":"<<row.hunt_successes
       <<",\"rules_id\":"<<row.rules_id
       <<",\"mechanic_bits\":"<<row.mechanic_bits
       <<",\"first_discoveries\":"<<row.first_discoveries
       <<",\"upgrades\":"<<row.upgrades
       <<",\"research_labor_completed\":"<<row.research_labor_completed
       <<",\"rediscoveries\":"<<row.rediscoveries
       <<",\"losses\":"<<row.losses
       <<",\"teachings\":"<<row.teachings
       <<",\"abandoned_labor\":"<<row.abandoned_labor
       <<",\"material_wood\":"<<row.material_wood
       <<",\"material_stone\":"<<row.material_stone
       <<",\"material_food\":"<<row.material_food
       <<",\"research_active_max\":"<<row.research_active_max
       <<",\"research_active_sum\":"<<row.research_active_sum
       <<",\"crop_units\":"<<row.crop_units
       <<",\"dried_units\":"<<row.dried_units
       <<",\"drying_failed\":"<<row.drying_failed
       <<",\"fresh_deposited\":"<<row.fresh_deposited
       <<",\"dried_completed\":"<<row.dried_completed
       <<",\"fresh_spoiled\":"<<row.fresh_spoiled
       <<",\"dried_spoiled\":"<<row.dried_spoiled
       <<",\"world_event_roll\":"<<row.world_event_roll
       <<",\"world_event_tick\":"<<row.world_event_tick
       <<",\"world_event_selected\":\""<<(row.world_event_selected?row.world_event_selected:"")<<"\""
       <<",\"world_event_outcome\":\""<<(row.world_event_outcome?row.world_event_outcome:"")<<"\""
       <<",\"world_event_category\":\""<<(row.world_event_category?row.world_event_category:"")<<"\""
       <<",\"world_event_enabled\":"<<(row.world_event_enabled?"true":"false")
       <<",\"world_event_evaluated\":"<<(row.world_event_evaluated?"true":"false")
       <<",\"world_event_duration_years\":"<<row.world_event_duration_years
       <<",\"active_food_percent\":"<<row.world_event_food_percent
       <<",\"active_water_percent\":"<<row.world_event_water_percent
       <<",\"active_wood_percent\":"<<row.world_event_wood_percent
       <<",\"active_fish_births_percent\":"<<row.world_event_fish_percent
       <<",\"active_wildlife_births_percent\":"<<row.world_event_wildlife_percent
       <<",\"active_disease_exposure_percent\":"<<row.world_event_disease_percent
       <<",\"active_winter_forage_percent\":"<<row.world_event_winter_percent
       <<",\"active_summer_evaporation_percent\":"<<row.world_event_summer_percent
       <<",\"active_livestock_births_percent\":"<<row.world_event_livestock_percent
       <<"}";
}

// Categories with no engine state. These are names, not measured zeros.
// Each approved benefit names a real action. None of those actions rolls,
// so none stores an eligible attempt or a configured/effective PPM pair.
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
