#pragma once
#include "lab_full_profile.hpp"
#ifndef PG_D1000_RESEARCH_PROBE
#error "lab statistics require the full-engine profile"
#endif
#include "../core/integrated_world.hpp"
#include "../core/admission_headroom.hpp"
#include "../core/annual_research.hpp"
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string>

namespace genesis::lab::full_engine {
inline constexpr std::uint64_t default_cadence=60;

struct YearRow {
    std::uint64_t requested_seed{},accepted_seed{},year{},tick{},cadence{},elapsed_ms{};
    std::uint64_t living{},peak{},births{},deaths{},pregnancies{},lost_gestations{},archive_count{};
    std::uint64_t starvation{},dehydration{},old_age{},childbirth{},disease{},parental_childbirth{};
    std::uint64_t infants{},children{},adolescents{},adults{},elders{};
    std::uint64_t active_remaining{},history_remaining{},gestation_remaining{};
    std::uint64_t food{},water{},wood{},stone{};
    std::uint64_t wildlife{},fish{};
    std::uint64_t discoveries{},research_attempts{},research_successes{};
    std::uint64_t research_failures{},research_abandoned{},research_active{};
    std::uint64_t annual_attempts{},annual_failures{},annual_advances{};
    std::uint64_t configured_ppm{},effective_ppm{};
    std::uint64_t portable_consumed_food{},portable_consumed_water{},portable_spoiled_food{};
    std::uint64_t meals{},cooking_wood{},stored_food{},food_deposited{},food_withdrawn{},food_spoiled{};
    std::uint64_t ecology_food{},ecology_water{},ecology_meals{},ecology_hunted{},ecology_predation{};
    std::uint64_t fish_births{},fish_deaths{},fish_caught{};
    std::uint64_t livestock_meat{},crop_harvests{},crop_drought_losses{},crop_spoilage_losses{};
    std::uint64_t hunt_attempts{},hunt_successes{};
    std::uint16_t rules_id{};
    std::uint64_t mechanic_bits{};
    const char* status{};
    const char* capacity_limit{};
};

inline const char* capacity_limit(const AdmissionHeadroom& headroom) noexcept {
    if(!headroom.valid) return "invalid";
    const bool active=!headroom.active_remaining;
    const bool history=!headroom.history_remaining;
    if(active&&history) return "active+history";
    if(active) return "active";
    if(history) return "history";
    return "";
}

inline YearRow capture(const integrated::State& state,std::uint64_t requested,std::uint64_t year,
                       std::uint64_t peak,std::uint64_t cadence,std::uint64_t elapsed_ms,
                       const char* status) {
    const auto& w=state.world;
    YearRow row{};
    row.requested_seed=requested;
    row.accepted_seed=w.seed;
    row.year=year;
    row.tick=w.tick;
    row.cadence=cadence;
    row.elapsed_ms=elapsed_ms;
    row.living=w.descendant_count+2;
    row.peak=peak;
    row.births=w.next_citizen_id-3;
    row.deaths=w.archive_count;
    row.pregnancies=w.pregnancy_count;
    row.lost_gestations=w.lost_gestations;
    row.archive_count=w.archive_count;
    for(std::size_t i=0;i<w.archive_count;++i) {
        switch(w.archive[i].cause) {
        case DeathCause::starvation: ++row.starvation; break;
        case DeathCause::dehydration: ++row.dehydration; break;
        case DeathCause::old_age: ++row.old_age; break;
        case DeathCause::childbirth: ++row.childbirth; break;
        case DeathCause::disease: ++row.disease; break;
        case DeathCause::parental_childbirth: ++row.parental_childbirth; break;
        }
    }
    if(row.starvation+row.dehydration+row.old_age+row.childbirth+row.disease+row.parental_childbirth!=row.deaths)
        throw std::runtime_error("death cause accounting does not match the archive");
    for(std::size_t i=0;i<w.descendant_count;++i) {
        switch(life_stage(w.descendants[i],w.tick)) {
        case LifeStage::infant: ++row.infants; break;
        case LifeStage::child: ++row.children; break;
        case LifeStage::adolescent: ++row.adolescents; break;
        case LifeStage::adult: ++row.adults; break;
        case LifeStage::elder: ++row.elders; break;
        }
    }
    const auto headroom=admission_headroom(w);
    row.active_remaining=headroom.active_remaining;
    row.history_remaining=headroom.history_remaining;
    row.gestation_remaining=headroom.gestation_remaining;
    row.capacity_limit=capacity_limit(headroom);
    for(const auto& tile:w.tiles) {
        row.food+=tile.food;
        row.water+=tile.water;
        row.wood+=tile.wood;
        row.stone+=tile.stone;
    }
    row.wildlife=wildlife::population(state.wild);
    row.fish=freshwater::population(state.fish);
    row.discoveries=discovery::discovered(state.knowledge);
    row.research_attempts=state.knowledge.attempts;
    row.research_successes=state.knowledge.successes;
    row.research_failures=state.knowledge.failures;
    row.research_abandoned=state.knowledge.abandoned;
    row.research_active=state.knowledge.job.active?1u:0u;
    for(const auto& owner:state.knowledge.annual) {
        for(const auto& tech:owner) {
            if(!annual_research::exposure_valid(tech.configured_ppm,tech.attempts)||
               !annual_research::exposure_valid(tech.effective_ppm,tech.attempts)||
               tech.failures>tech.attempts||tech.advances!=tech.attempts-tech.failures)
                throw std::runtime_error("annual research exposure is inconsistent");
            row.annual_attempts+=tech.attempts;
            row.annual_failures+=tech.failures;
            row.annual_advances+=tech.advances;
            row.configured_ppm+=tech.configured_ppm;
            row.effective_ppm+=tech.effective_ppm;
        }
    }
    row.portable_consumed_food=w.supplies.consumed_food;
    row.portable_consumed_water=w.supplies.consumed_water;
    row.portable_spoiled_food=w.supplies.spoiled_food;
    row.meals=state.cooked.meals;
    row.cooking_wood=state.cooked.wood;
    row.stored_food=state.reserve.balance;
    row.food_deposited=state.reserve.deposited;
    row.food_withdrawn=state.reserve.withdrawn;
    row.food_spoiled=state.reserve.spoiled;
    row.ecology_food=state.ecology.food;
    row.ecology_water=state.ecology.water;
    row.ecology_meals=state.ecology.meals;
    row.ecology_hunted=state.ecology.hunted;
    row.ecology_predation=state.ecology.predation;
    row.fish_births=state.fish.births;
    row.fish_deaths=state.fish.deaths;
    row.fish_caught=state.fish.caught;
    row.livestock_meat=state.animals.meat_produced;
    row.crop_harvests=multi_field::harvests(state.farms);
    for(const auto& crop:state.farms.crops) {
        row.crop_drought_losses+=crop.drought_losses;
        row.crop_spoilage_losses+=crop.spoilage_losses;
    }
    row.hunt_attempts=state.ecology.hunt_attempts;
    row.hunt_successes=state.ecology.hunt_successes;
    row.rules_id=state.laws.id;
    row.mechanic_bits=state.laws.mechanic_bits;
    row.status=status;
    return row;
}

inline void write_csv_header(std::ostream& out) {
    out<<"requested_seed,accepted_seed,year,tick,status,capacity_limit,cadence,elapsed_ms,"
         "living,peak,births,deaths,pregnancies,lost_gestations,archive_count,"
         "starvation,dehydration,old_age,childbirth,disease,parental_childbirth,"
         "infants,children,adolescents,adults,elders,"
         "active_remaining,history_remaining,gestation_remaining,"
         "food,water,wood,stone,wildlife,fish,"
         "discoveries,research_attempts,research_successes,research_failures,research_abandoned,research_active,"
         "annual_attempts,annual_failures,annual_advances,configured_ppm,effective_ppm,"
         "portable_consumed_food,portable_consumed_water,portable_spoiled_food,"
         "meals,cooking_wood,stored_food,food_deposited,food_withdrawn,food_spoiled,"
         "ecology_food,ecology_water,ecology_meals,ecology_hunted,ecology_predation,"
         "fish_births,fish_deaths,fish_caught,livestock_meat,crop_harvests,"
         "crop_drought_losses,crop_spoilage_losses,hunt_attempts,hunt_successes,"
         "rules_id,mechanic_bits\n";
}

inline void write_csv_row(std::ostream& out,const YearRow& row) {
    out<<row.requested_seed<<','<<row.accepted_seed<<','<<row.year<<','<<row.tick<<','
       <<row.status<<','<<row.capacity_limit<<','<<row.cadence<<','<<row.elapsed_ms<<','
       <<row.living<<','<<row.peak<<','<<row.births<<','<<row.deaths<<','
       <<row.pregnancies<<','<<row.lost_gestations<<','<<row.archive_count<<','
       <<row.starvation<<','<<row.dehydration<<','<<row.old_age<<','<<row.childbirth<<','
       <<row.disease<<','<<row.parental_childbirth<<','
       <<row.infants<<','<<row.children<<','<<row.adolescents<<','<<row.adults<<','<<row.elders<<','
       <<row.active_remaining<<','<<row.history_remaining<<','<<row.gestation_remaining<<','
       <<row.food<<','<<row.water<<','<<row.wood<<','<<row.stone<<','<<row.wildlife<<','<<row.fish<<','
       <<row.discoveries<<','<<row.research_attempts<<','<<row.research_successes<<','
       <<row.research_failures<<','<<row.research_abandoned<<','<<row.research_active<<','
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
       <<row.rules_id<<','<<row.mechanic_bits<<'\n';
}

inline void write_json_row(std::ostream& out,const YearRow& row) {
    out<<"{\"requested_seed\":"<<row.requested_seed
       <<",\"accepted_seed\":"<<row.accepted_seed
       <<",\"year\":"<<row.year
       <<",\"tick\":"<<row.tick
       <<",\"status\":\""<<row.status<<"\""
       <<",\"capacity_limit\":\""<<row.capacity_limit<<"\""
       <<",\"cadence\":"<<row.cadence
       <<",\"elapsed_ms\":"<<row.elapsed_ms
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
       <<"}";
}
} // namespace genesis::lab::full_engine
