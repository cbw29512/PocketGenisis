#pragma once
#include "lab_full_statistics_types.hpp"
#include "../core/integrated_world.hpp"
#include "../core/annual_research.hpp"
#include <stdexcept>
#include <string>

namespace genesis::lab::full_engine {
inline YearRow capture(const integrated::State& state,std::uint64_t requested,std::uint64_t year,
                       std::uint64_t peak,std::uint64_t cadence,const char* status,
                       std::uint64_t active_max=0,std::uint64_t active_sum=0,
                       std::uint64_t fresh_deposited=0,std::uint64_t dried_completed=0,
                       std::uint64_t fresh_spoiled=0,std::uint64_t dried_spoiled=0) {
    const auto& w=state.world;
    YearRow row{};
    row.requested_seed=requested;
    row.accepted_seed=w.seed;
    row.admission_attempts=state.founding.attempts;
    row.year=year;
    row.tick=w.tick;
    row.cadence=cadence;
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
    row.first_discoveries=row.discoveries;
    row.upgrades=discovery::retained_upgrades(state.knowledge);
    row.research_labor_completed=discovery::completed_research_labor(state.knowledge);
    row.rediscoveries=state.knowledge.rediscoveries;
    row.losses=state.knowledge.losses;
    row.teachings=state.knowledge.teachings;
    row.abandoned_labor=state.knowledge.abandoned_labor;
    row.material_wood=state.knowledge.material_wood;
    row.material_stone=state.knowledge.material_stone;
    row.material_food=state.knowledge.material_food;
    for(const auto& crop:state.farms.crops) row.crop_units+=crop.food;
    row.dried_units=state.reserve.dried;
    row.drying_failed=state.reserve.drying_failed;
    row.fresh_deposited=fresh_deposited;
    row.dried_completed=dried_completed;
    row.fresh_spoiled=fresh_spoiled;
    row.dried_spoiled=dried_spoiled;
    row.research_attempts=state.knowledge.attempts;
    row.research_successes=state.knowledge.successes;
    row.research_failures=state.knowledge.failures;
    row.research_abandoned=state.knowledge.abandoned;
    row.research_active=discovery::active_experiments(state.knowledge);
    row.research_active_max=active_max;
    row.research_active_sum=active_sum;
    const auto contributor_year=w.tick/discovery::normal_cadence+1;
    for(std::uint32_t community=0;community<state.knowledge.community_count;++community) {
        const auto& community_state=state.knowledge.communities[community];
        if(community_state.contributors_year==contributor_year)
            row.research_contributors+=community_state.contributors;
        for(const auto& tech:community_state.annual) {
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
    if(year) {
        const auto& event=state.falls.scheduled;
        if(event.year!=year||!annual_world::valid(event))
            throw std::runtime_error("annual world-event schedule missing or invalid");
        const auto& selected=annual_world::selected(event.roll);
        const auto& effective=annual_world::effective(event.roll);
        const auto active=annual_world::rates_at(w.seed,w.tick);
        row.world_event_roll=event.roll;
        row.world_event_tick=event.tick;
        row.world_event_duration_years=effective.duration_years;
        row.world_event_evaluated=state.falls.evaluated_year==year;
        row.world_event_selected=selected.id;
        row.world_event_outcome=annual_world::name(event);
        row.world_event_category=event_category_name(effective.category);
        row.world_event_enabled=selected.enabled;
        row.world_event_food_percent=active.food;
        row.world_event_water_percent=active.water;
        row.world_event_wood_percent=active.wood;
        row.world_event_fish_percent=active.fish_births;
        row.world_event_wildlife_percent=active.wild_births;
        row.world_event_disease_percent=active.disease_exposure;
        row.world_event_winter_percent=active.winter_forage;
        row.world_event_summer_percent=active.summer_evaporation;
        row.world_event_livestock_percent=active.livestock_births;
        if(!row.world_event_evaluated)
            throw std::runtime_error("annual world event was not evaluated by year boundary");
    }
    row.status=status;
    return row;
}

// Observer digest of the authoritative state. Reads fields only; no RNG draw.
}
