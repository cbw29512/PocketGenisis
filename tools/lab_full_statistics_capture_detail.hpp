#pragma once
#include "lab_full_statistics_types.hpp"
#include "lab_full_statistics_population.hpp"
#include "../core/integrated_world.hpp"
#include "../core/annual_research.hpp"
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
#include "lab_spectrum_catalog.hpp"
#endif
#include <stdexcept>

namespace genesis::lab::full_engine {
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    discovery::community_lifecycle::Totals all{};
    if(!discovery::community_lifecycle::aggregate(knowledge,contributor_year,all))
        throw std::runtime_error("unreconciled cumulative community research");
    row.annual_attempts=all.attempts;row.annual_failures=all.failures;
    row.annual_advances=all.advances;row.configured_ppm=all.configured_ppm;
    row.effective_ppm=all.effective_ppm;row.research_contributors=all.contributors;
#else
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
#endif
}
inline void capture_economy(const integrated::State& state,YearRow& row,std::uint64_t year,
                            std::uint64_t fresh_deposited,std::uint64_t dried_completed,
                            std::uint64_t fresh_spoiled,std::uint64_t dried_spoiled) {
    const auto& world=state.world;
    row.fresh_deposited=fresh_deposited;row.dried_completed=dried_completed;
    row.fresh_spoiled=fresh_spoiled;row.dried_spoiled=dried_spoiled;
    for(const auto& crop:state.farms.crops)row.crop_units+=crop.food;
    row.dried_units=storage::total(state.reserve,&storage::LocalState::dried);row.drying_failed=storage::total(state.reserve,&storage::LocalState::drying_failed);
    row.portable_consumed_food=world.supplies.consumed_food;
    row.portable_consumed_water=world.supplies.consumed_water;
    row.portable_spoiled_food=world.supplies.spoiled_food;
    row.meals=state.cooked.meals;row.cooking_wood=state.cooked.wood;
    row.stored_food=storage::total(state.reserve,&storage::LocalState::balance);row.food_deposited=storage::total(state.reserve,&storage::LocalState::deposited);
    row.food_withdrawn=storage::total(state.reserve,&storage::LocalState::withdrawn);row.food_spoiled=storage::total(state.reserve,&storage::LocalState::spoiled);
    row.ecology_food=state.ecology.food;row.ecology_water=state.ecology.water;
    row.ecology_meals=state.ecology.meals;row.ecology_hunted=state.ecology.hunted;
    row.ecology_predation=state.ecology.predation;
    row.fish_births=state.fish.births;row.fish_deaths=state.fish.deaths;
    row.fish_caught=state.fish.caught;row.livestock_meat=livestock::meat_produced(state.animals);
    row.crop_harvests=multi_field::harvests(state.farms);
    for(const auto& crop:state.farms.crops) {
        row.crop_drought_losses+=crop.drought_losses;
        row.crop_spoilage_losses+=crop.spoilage_losses;
    }
    row.hunt_attempts=state.ecology.hunt_attempts;
    row.hunt_successes=state.ecology.hunt_successes;
    row.rules_id=state.laws.id;row.mechanic_bits=state.laws.mechanic_bits;
    // The summary year counts completed years; a partial checkpoint can
    // already be inside the next calendar year. Do not mislabel its event.
    const auto event_year=annual_world::year_at(world.tick);
    if(year!=world.tick/ticks_per_year)
        throw std::runtime_error("annual summary year disagrees with world tick");
    if(event_year) {
        const auto& event=state.falls.scheduled;
        if(event.year!=event_year||!annual_world::valid(event)||!annual_world::matches_seed(event,world.seed,world.tick))
            throw std::runtime_error("annual world-event schedule missing or invalid");
        const auto active=annual_policy::rates_at(world.seed,world.tick);
        row.world_event_tick=event.tick;
        row.world_event_evaluated=state.falls.evaluated_year==event_year;
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
        const auto proposal=event_spectrum::schedule(world.seed,event_year);
        const auto m=event_spectrum::modifier(proposal.face);
        using E=event_spectrum::Effect;
        row.world_event_roll=proposal.face; // Displayed 1..1000 in spectrum profile.
        row.world_event_duration_years=m.duration_years;
        row.world_event_selected=event_spectrum::title(proposal.face).data();
        row.world_event_outcome=m.effect==E::reserved?"reserved_no_effect":
            m.effect==E::neutral?"neutral":row.world_event_evaluated?"mapped_rate":"scheduled_rate";
        row.world_event_category=spectrum_band_name(proposal.band);
        row.world_event_enabled=m.effect!=E::reserved;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(spectrum_impact::admitted(proposal)){
            row.world_event_enabled=true;
            row.world_event_outcome=row.world_event_evaluated?"mapped_stock":"scheduled_stock";
        }else if(spectrum_disaster::admitted(proposal)){
            row.world_event_enabled=true;
            row.world_event_outcome=row.world_event_evaluated?"mapped_disaster":"scheduled_disaster";
        }
#endif
#else
        const auto& selected=annual_world::selected(event.roll);
        const auto& effective=annual_world::effective(event.roll);
        row.world_event_roll=event.roll;
        row.world_event_duration_years=effective.duration_years;
        row.world_event_selected=selected.id;row.world_event_outcome=annual_world::name(event);
        row.world_event_category=event_category_name(effective.category);
        row.world_event_enabled=selected.enabled;
#endif
        row.world_event_food_percent=active.food;row.world_event_water_percent=active.water;
        row.world_event_wood_percent=active.wood;row.world_event_fish_percent=active.fish_births;
        row.world_event_wildlife_percent=active.wild_births;
        row.world_event_disease_percent=active.disease_exposure;
        row.world_event_winter_percent=active.winter_forage;
        row.world_event_summer_percent=active.summer_evaporation;
        row.world_event_livestock_percent=active.livestock_births;
        if(row.world_event_evaluated!=(world.tick>=event.tick))
            throw std::runtime_error("annual event execution disagrees with calendar position");
    }
}
}
