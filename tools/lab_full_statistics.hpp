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
    std::uint64_t requested_seed{},accepted_seed{},admission_attempts{};
    std::uint64_t year{},tick{},cadence{};
    std::uint64_t living{},peak{},births{},deaths{},pregnancies{},lost_gestations{},archive_count{};
    std::uint64_t starvation{},dehydration{},old_age{},childbirth{},disease{},parental_childbirth{};
    std::uint64_t infants{},children{},adolescents{},adults{},elders{};
    std::uint64_t active_remaining{},history_remaining{},gestation_remaining{};
    std::uint64_t food{},water{},wood{},stone{};
    std::uint64_t wildlife{},fish{};
    std::uint64_t discoveries{},research_attempts{},research_successes{};
    std::uint64_t research_failures{},research_abandoned{},research_active{};
    std::uint64_t research_contributors{};
    std::uint64_t research_active_max{},research_active_sum{};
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
    std::uint64_t first_discoveries{},upgrades{},research_labor_completed{};
    std::uint64_t rediscoveries{},losses{},teachings{},abandoned_labor{};
    std::uint64_t material_wood{},material_stone{},material_food{};
    std::uint32_t world_event_roll{};
    std::uint64_t world_event_tick{};
    unsigned world_event_duration_years{};
    unsigned world_event_food_percent{100},world_event_water_percent{100},world_event_wood_percent{100};
    unsigned world_event_fish_percent{100},world_event_wildlife_percent{100};
    unsigned world_event_disease_percent{100},world_event_winter_percent{100};
    unsigned world_event_summer_percent{100},world_event_livestock_percent{100};
    bool world_event_evaluated{},world_event_enabled{};
    const char* world_event_selected{};
    const char* world_event_outcome{};
    const char* world_event_category{};
    std::uint64_t crop_units{},dried_units{},drying_failed{};
    std::uint64_t fresh_deposited{},dried_completed{},fresh_spoiled{},dried_spoiled{};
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
struct Digest {
    std::uint64_t h=14695981039346656037ULL;
    void add(std::uint64_t v) noexcept { h^=v; h*=1099511628211ULL; }
};
inline void add_citizen(Digest& d,const Citizen& c) noexcept {
    d.add(c.id); d.add(c.x); d.add(c.y);
    for(auto trait:c.personality) d.add(trait);
#ifdef PG_INHERITED_ENDURANCE_PROBE
    d.add(c.endurance);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
    d.add(c.perception);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
    d.add(c.constitution);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
    d.add(c.strength);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    d.add(c.intelligence);
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    for(auto n:c.parental_aptitude) d.add(static_cast<std::uint8_t>(n));
    d.add(c.childhood_meals);
#endif
#ifdef PG_DEPRIVATION_CLOCK_PROBE
    d.add(c.food_exposure); d.add(c.water_exposure); d.add(c.recovery_ticks);
#endif
#ifdef PG_SKILLS_PROBE
    for(const auto& entry:c.skills) {
        d.add(static_cast<std::uint16_t>(entry.id)); d.add(entry.xp); d.add(entry.remainder);
    }
#endif
    d.add(c.hunger); d.add(c.thirst);
#ifdef PG_RESOURCE_MEMORY_PROBE
    d.add(c.remembered.food); d.add(c.remembered.water);
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    d.add(c.carried.food_until); d.add(c.carried.food); d.add(c.carried.water);
#endif
#ifdef PG_FATIGUE_PROBE
    d.add(c.fatigue); d.add(c.rest_intent);
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    d.add(c.reproductive_drive);
#endif
#ifdef PG_MORTAL_FARMING_PROBE
    d.add(c.farming_lessons);
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    d.add(c.maintenance_learned);
#endif
    d.add(static_cast<std::uint8_t>(c.action));
    d.add(c.parent1); d.add(c.parent2); d.add(c.birth_tick);
    d.add(c.guardian_id); d.add(c.guardian_since_tick);
    d.add(static_cast<std::uint8_t>(c.purpose));
    d.add(c.health); d.add(c.lifespan_years);
    d.add(static_cast<std::uint8_t>(c.birth_outcome));
    for(const auto& disease:c.diseases) {
        d.add(disease.illness); d.add(disease.immunity); d.add(disease.resistance);
    }
}
inline std::uint64_t world_digest(const integrated::State& state) noexcept {
    Digest d;
    const auto& w=state.world;
    d.add(w.seed); d.add(w.tick); d.add(w.descendant_count); d.add(w.archive_count);
    d.add(w.next_citizen_id); d.add(w.lost_gestations); d.add(w.pregnancy_count);
    d.add(state.cadence); d.add(state.initial_wild);
    d.add(state.laws.id); d.add(state.laws.mechanic_bits); d.add(state.laws.cadence);
    d.add(state.founding.requested_seed); d.add(state.founding.accepted_seed);
    d.add(state.founding.attempts); d.add(state.founding.accepted?1u:0u);
    d.add(state.founding.report.spawn_a); d.add(state.founding.report.spawn_b);
    for(const auto& stream:w.streams) d.add(stream.state);
    for(const auto& founder:w.founders) add_citizen(d,founder);
    for(std::size_t i=0;i<w.descendant_count;++i) add_citizen(d,w.descendants[i]);
    for(std::size_t i=0;i<w.pregnancy_count;++i) {
        d.add(w.pregnancies[i].parent1); d.add(w.pregnancies[i].parent2); d.add(w.pregnancies[i].due_tick);
    }
    for(std::size_t i=0;i<w.archive_count;++i) {
        add_citizen(d,w.archive[i].citizen);
        d.add(w.archive[i].death_tick); d.add(static_cast<std::uint8_t>(w.archive[i].cause));
    }
    for(const auto& tile:w.tiles) {
        d.add(tile.food); d.add(tile.wood); d.add(tile.water); d.add(tile.stone);
    }
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    const auto& supplies=w.supplies;
    d.add(supplies.gathered_food); d.add(supplies.gathered_water);
    d.add(supplies.consumed_food); d.add(supplies.consumed_water);
    d.add(supplies.shared_food); d.add(supplies.shared_water); d.add(supplies.spoiled_food);
#endif
    d.add(terrain_probe::fingerprint(state.terrain));
    for(const auto& cell:state.drainage.cells) {
        d.add(cell.downstream); d.add(cell.area); d.add(cell.runoff);
    }
    for(const auto& tile:state.wild.tiles) {
        for(auto count:tile.count) d.add(count);
        d.add(tile.meat);
#ifdef PG_WILDLIFE_AGE_PROBE
        for(auto n:tile.young) d.add(n);
        for(auto n:tile.older_young) d.add(n);
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
        for(auto n:tile.food_reserve) d.add(n);
        for(auto n:tile.water_reserve) d.add(n);
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
        d.add(tile.forage_stock);
#endif
    }
    for(auto flag:state.wild.developed) d.add(flag);
    for(const auto& cell:state.fish.cells) {
        d.add(cell.habitat); d.add(cell.fish); d.add(cell.forage);
    }
    d.add(state.fish.initial); d.add(state.fish.births); d.add(state.fish.deaths);
    d.add(state.fish.caught); d.add(state.fish.last_pulse);
    const auto& knowledge=state.knowledge;
    d.add(knowledge.attempts); d.add(knowledge.successes); d.add(knowledge.failures);
    d.add(knowledge.abandoned); d.add(knowledge.known[0]); d.add(knowledge.known[1]);
    d.add(knowledge.job.active?1u:0u); d.add(knowledge.job.owner); d.add(knowledge.job.tech);
    d.add(knowledge.job.work); d.add(knowledge.job.researcher);
#ifdef PG_D1000_RESEARCH_PROBE
    d.add(knowledge.experiment_count);
    for(std::uint32_t i=0;i<knowledge.experiment_count;++i) {
        const auto& e=knowledge.experiments[i];
        d.add(e.active?1u:0u); d.add(e.tech); d.add(e.work); d.add(e.researcher);
        d.add(e.community); d.add(e.last_work_tick);
    }
#endif
    d.add(knowledge.rediscoveries); d.add(knowledge.losses); d.add(knowledge.teachings);
    d.add(knowledge.material_wood); d.add(knowledge.material_stone); d.add(knowledge.material_food);
    d.add(knowledge.abandoned_labor); d.add(knowledge.holder_count); d.add(knowledge.community_count);
    for(std::uint32_t i=0;i<knowledge.holder_count;++i) {
        d.add(knowledge.holders[i].id); d.add(knowledge.holders[i].known);
        d.add(knowledge.holders[i].community);
        d.add(knowledge.holders[i].contributed_year);
    }
#ifdef PG_D1000_RESEARCH_PROBE
    for(std::uint32_t c=0;c<knowledge.community_count;++c) {
        d.add(knowledge.communities[c].id);
        d.add(knowledge.communities[c].contributors_year);
        d.add(knowledge.communities[c].contributors);
        for(const auto& tech:knowledge.communities[c].annual) {
        d.add(tech.last_year); d.add(tech.attempts); d.add(tech.failures); d.add(tech.advances);
        d.add(tech.level); d.add(tech.historical_max); d.add(tech.checked?1u:0u);
        d.add(tech.configured_ppm); d.add(tech.effective_ppm);
        }
    }
#endif
    const auto& ecology=state.ecology;
    d.add(ecology.births); d.add(ecology.deaths); d.add(ecology.hunted); d.add(ecology.meals);
    d.add(ecology.food); d.add(ecology.water); d.add(ecology.predation); d.add(ecology.spoiled);
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
    d.add(ecology.hunt_attempts); d.add(ecology.hunt_successes);
#endif
    d.add(state.animals.meat_produced);
    for(const auto& group:state.animals.groups) {
        d.add(group.count); d.add(group.captured); d.add(group.births);
        d.add(group.deaths); d.add(group.harvested);
    }
    for(const auto& crop:state.farms.crops) {
        d.add(crop.food); d.add(crop.water); d.add(crop.distributed);
        d.add(crop.drought_losses); d.add(crop.spoilage_losses);
    }
    d.add(state.reserve.balance); d.add(state.cooked.meals); d.add(state.cooked.wood);
    return d.h;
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
} // namespace genesis::lab::full_engine
