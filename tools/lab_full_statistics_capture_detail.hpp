#pragma once
#include "lab_full_statistics_types.hpp"
#include "../core/integrated_world.hpp"
#include "../core/annual_research.hpp"
#include <limits>
#include <stdexcept>

namespace genesis::lab::full_engine {
inline void capture_population(const integrated::State& state,YearRow& row,
                               const HistorySummary* history=nullptr) {
    const auto& world=state.world;
    const HistorySummary empty{};
    const auto& external=history?*history:empty;
    if(external.external_count>std::numeric_limits<std::uint64_t>::max()-world.archive_count)
        throw std::runtime_error("cumulative death count overflow");
    row.living=world.descendant_count+2;row.births=world.next_citizen_id-3;
    row.external_archive_count=external.external_count;
    row.resident_archive_count=world.archive_count;
    row.deaths=external.external_count+world.archive_count;
    row.archive_count=row.deaths;row.pregnancies=world.pregnancy_count;
    row.lost_gestations=world.lost_gestations;
    auto add=[](std::uint64_t& total,std::uint64_t value) {
        if(value>std::numeric_limits<std::uint64_t>::max()-total)
            throw std::runtime_error("death-cause statistic overflow");
        total+=value;
    };
    add(row.starvation,external.external_causes[0]);
    add(row.dehydration,external.external_causes[1]);
    add(row.old_age,external.external_causes[2]);
    add(row.childbirth,external.external_causes[3]);
    add(row.disease,external.external_causes[4]);
    add(row.parental_childbirth,external.external_causes[5]);
    for(std::size_t i=0;i<world.archive_count;++i) {
        switch(world.archive[i].cause) {
        case DeathCause::starvation:add(row.starvation,1);break;
        case DeathCause::dehydration:add(row.dehydration,1);break;
        case DeathCause::old_age:add(row.old_age,1);break;
        case DeathCause::childbirth:add(row.childbirth,1);break;
        case DeathCause::disease:add(row.disease,1);break;
        case DeathCause::parental_childbirth:add(row.parental_childbirth,1);break;
        default:throw std::runtime_error("unknown resident death cause");
        }
    }
    const auto causes=row.starvation+row.dehydration+row.old_age+row.childbirth+
        row.disease+row.parental_childbirth;
    if(causes!=row.deaths||external.external_causes[0]+external.external_causes[1]+
       external.external_causes[2]+external.external_causes[3]+external.external_causes[4]+
       external.external_causes[5]!=external.external_count)
        throw std::runtime_error("cumulative death-cause accounting mismatch");
    for(std::size_t i=0;i<world.descendant_count;++i) {
        switch(life_stage(world.descendants[i],world.tick)) {
        case LifeStage::infant:++row.infants;break;
        case LifeStage::child:++row.children;break;
        case LifeStage::adolescent:++row.adolescents;break;
        case LifeStage::adult:++row.adults;break;
        case LifeStage::elder:++row.elders;break;
        }
    }
    const auto headroom=admission_headroom(world);
    row.active_remaining=headroom.active_remaining;
    row.history_remaining=headroom.history_remaining;
    row.gestation_remaining=headroom.gestation_remaining;
    row.capacity_limit=capacity_limit(headroom);
    for(const auto& tile:world.tiles) {
        row.food+=tile.food;row.water+=tile.water;row.wood+=tile.wood;row.stone+=tile.stone;
    }
    row.wildlife=wildlife::population(state.wild);
    row.fish=freshwater::population(state.fish);
}
inline void capture_research(const integrated::State& state,YearRow& row,
                             std::uint64_t active_max,std::uint64_t active_sum) {
    const auto& knowledge=state.knowledge;
    row.discoveries=discovery::discovered(knowledge);
    row.first_discoveries=row.discoveries;
    row.upgrades=discovery::retained_upgrades(knowledge);
    row.research_labor_completed=discovery::completed_research_labor(knowledge);
    row.rediscoveries=knowledge.rediscoveries;row.losses=knowledge.losses;
    row.teachings=knowledge.teachings;row.abandoned_labor=knowledge.abandoned_labor;
    row.material_wood=knowledge.material_wood;row.material_stone=knowledge.material_stone;
    row.material_food=knowledge.material_food;
    row.research_attempts=knowledge.attempts;row.research_successes=knowledge.successes;
    row.research_failures=knowledge.failures;row.research_abandoned=knowledge.abandoned;
    row.research_active=discovery::active_experiments(knowledge);
    row.research_active_max=active_max;row.research_active_sum=active_sum;
    const auto contributor_year=state.world.tick/discovery::normal_cadence+1;
    for(std::uint32_t community=0;community<knowledge.community_count;++community) {
        const auto& community_state=knowledge.communities[community];
        if(community_state.contributors_year==contributor_year)
            row.research_contributors+=community_state.contributors;
        for(const auto& tech:community_state.annual) {
            if(!annual_research::exposure_valid(tech.configured_ppm,tech.attempts)||
               !annual_research::exposure_valid(tech.effective_ppm,tech.attempts)||
               tech.failures>tech.attempts||tech.advances!=tech.attempts-tech.failures)
                throw std::runtime_error("annual research exposure is inconsistent");
            row.annual_attempts+=tech.attempts;row.annual_failures+=tech.failures;
            row.annual_advances+=tech.advances;row.configured_ppm+=tech.configured_ppm;
            row.effective_ppm+=tech.effective_ppm;
        }
    }
}
inline void capture_economy(const integrated::State& state,YearRow& row,std::uint64_t year,
                            std::uint64_t fresh_deposited,std::uint64_t dried_completed,
                            std::uint64_t fresh_spoiled,std::uint64_t dried_spoiled) {
    const auto& world=state.world;
    row.fresh_deposited=fresh_deposited;row.dried_completed=dried_completed;
    row.fresh_spoiled=fresh_spoiled;row.dried_spoiled=dried_spoiled;
    for(const auto& crop:state.farms.crops)row.crop_units+=crop.food;
    row.dried_units=state.reserve.dried;row.drying_failed=state.reserve.drying_failed;
    row.portable_consumed_food=world.supplies.consumed_food;
    row.portable_consumed_water=world.supplies.consumed_water;
    row.portable_spoiled_food=world.supplies.spoiled_food;
    row.meals=state.cooked.meals;row.cooking_wood=state.cooked.wood;
    row.stored_food=state.reserve.balance;row.food_deposited=state.reserve.deposited;
    row.food_withdrawn=state.reserve.withdrawn;row.food_spoiled=state.reserve.spoiled;
    row.ecology_food=state.ecology.food;row.ecology_water=state.ecology.water;
    row.ecology_meals=state.ecology.meals;row.ecology_hunted=state.ecology.hunted;
    row.ecology_predation=state.ecology.predation;
    row.fish_births=state.fish.births;row.fish_deaths=state.fish.deaths;
    row.fish_caught=state.fish.caught;row.livestock_meat=state.animals.meat_produced;
    row.crop_harvests=multi_field::harvests(state.farms);
    for(const auto& crop:state.farms.crops) {
        row.crop_drought_losses+=crop.drought_losses;
        row.crop_spoilage_losses+=crop.spoilage_losses;
    }
    row.hunt_attempts=state.ecology.hunt_attempts;
    row.hunt_successes=state.ecology.hunt_successes;
    row.rules_id=state.laws.id;row.mechanic_bits=state.laws.mechanic_bits;
    if(year) {
        const auto& event=state.falls.scheduled;
        if(event.year!=year||!annual_world::valid(event))
            throw std::runtime_error("annual world-event schedule missing or invalid");
        const auto& selected=annual_world::selected(event.roll);
        const auto& effective=annual_world::effective(event.roll);
        const auto active=annual_world::rates_at(world.seed,world.tick);
        row.world_event_roll=event.roll;row.world_event_tick=event.tick;
        row.world_event_duration_years=effective.duration_years;
        row.world_event_evaluated=state.falls.evaluated_year==year;
        row.world_event_selected=selected.id;row.world_event_outcome=annual_world::name(event);
        row.world_event_category=event_category_name(effective.category);
        row.world_event_enabled=selected.enabled;
        row.world_event_food_percent=active.food;row.world_event_water_percent=active.water;
        row.world_event_wood_percent=active.wood;row.world_event_fish_percent=active.fish_births;
        row.world_event_wildlife_percent=active.wild_births;
        row.world_event_disease_percent=active.disease_exposure;
        row.world_event_winter_percent=active.winter_forage;
        row.world_event_summer_percent=active.summer_evaporation;
        row.world_event_livestock_percent=active.livestock_births;
        if(!row.world_event_evaluated)
            throw std::runtime_error("annual world event was not evaluated by year boundary");
    }
}
}
