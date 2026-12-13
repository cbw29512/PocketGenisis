#pragma once
#include "lab_evidence_file.hpp"
#include <string_view>
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_polity_history.hpp"
#include "../benchmarks/elecrow/observer_pixel_status.hpp"
#endif
#include "../core/integrated_world.hpp"
#include "lab_regional_statistics.hpp"
#include "lab_ecology_evidence.hpp"
#include "lab_hall.hpp"
#include "lab_building_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_food_stock_evidence.hpp"
#include "lab_enclosure_stock_evidence.hpp"
#include "lab_military_service_evidence.hpp"
#include "lab_war_evidence.hpp"
#include "lab_prospecting_evidence.hpp"
#endif
#ifdef PG_LAB_CAREER_EVIDENCE
#include "lab_career_position_evidence.hpp"
#include "lab_livestock_work_evidence.hpp"
#include "lab_food_work_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_carrying_evidence.hpp"
#endif
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
#include "lab_farm_work_evidence.hpp"
#endif
#include "lab_pixel_audit_fields.hpp"
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "lab_personality_parenthood_evidence.hpp"
#endif
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
#include "lab_spectrum_evidence.hpp"
#endif
#ifdef PG_LAB_DISEASE_EVIDENCE
#include "lab_disease_evidence.hpp"
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
#include "lab_predator_evidence.hpp"
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
#include "lab_work_accident_evidence.hpp"
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
#include "lab_recovery_evidence.hpp"
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
#include "lab_conflict_evidence.hpp"
#include "lab_conflict_pulse_evidence.hpp"
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
#include "lab_family_evidence.hpp"
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
#include "lab_technology_tool_evidence.hpp"
#include "lab_research_evidence.hpp"
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
#include "lab_animal_harvest_evidence.hpp"
#endif
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

namespace genesis::lab {
// Lab-only starting-location intervention. All map fields and live RNG
// remain untouched; this is not a new production admission policy.
inline bool start_in(std::unique_ptr<integrated::Simulation>& sim,const std::string& site){
    if(site=="natural")return true;
    using B=terrain_probe::Biome;
    B biome{};
    if(site=="lowland")biome=B::lowland;
    else if(site=="grassland")biome=B::grassland;
    else if(site=="forest")biome=B::forest;
    else throw std::runtime_error("unknown geography treatment");
    const auto& original=sim->state();
    auto s=std::make_unique<integrated::State>(original);
    if(s->world.tick)throw std::runtime_error("location intervention after founding");
    Rng rng{s->world.seed^0x4c4142535041574eULL};
    std::uint32_t count=0;
    std::size_t picked=world_admission::no_tile;
    for(std::size_t i=0;i<s->world.tiles.size();++i){
        if(i%width+1>=width||s->terrain.cells[i].biome!=biome||
           s->terrain.cells[i+1].biome!=biome||
           !world_admission::suitable(s->world.tiles[i],biome)||
           !world_admission::suitable(s->world.tiles[i+1],biome))continue;
        std::uint32_t roll{};rng.bounded(++count,roll);
        if(!roll)picked=i;
    }
    if(!count)return false; // no suitable treatment; never reroll a map.
    s->founding.report.spawn_a=picked;s->founding.report.spawn_b=picked+1;
    for(unsigned i=0;i<2;++i){
        auto& c=s->world.founders[i];
        c.x=static_cast<std::uint16_t>((picked+i)%width);
        c.y=static_cast<std::uint16_t>((picked+i)/width);
    }
    auto replacement=std::make_unique<integrated::Simulation>();
    if(!replacement->restore(*s,sim->observation()))
        throw std::runtime_error("geography treatment rejected");
    sim=std::move(replacement);
    return true;
}

class Evidence {
    EvidenceFile people_,events_,land_,services_,hall_;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    EvidenceFile council_events_,food_stocks_,enclosure_stocks_;
    std::array<food_council::State,construction::store_count> previous_councils_{};
    PolityHistory polity_history_;
    MilitaryServiceEvidence military_history_;
    WarEvidence war_history_;
    ProspectingEvidence prospecting_;
    void council_event(const integrated::State& s,const char* kind,unsigned slot){
        const auto& c=food_council::at(s.farms,slot);
        council_events_<<s.world.tick<<','<<kind<<','<<c.chair<<','<<c.since<<','
            <<c.formed<<','<<c.ended<<','<<c.coordinated<<','<<c.last_tick<<','
            <<c.last_actor<<','<<c.last_chair<<','<<c.last_field<<','<<c.last_task<<','
            <<(c.last_tick?construction::field_slot(c.last_field):0)<<','
            <<c.store<<','<<c.fields<<','<<c.last_store<<','<<slot<<','
            <<c.mandate_since<<','<<c.mandate_last_decision<<'\n';
        previous_councils_[slot]=c;
    }
#endif
    BuildingEvidence building_evidence_;
#ifdef PG_LAB_CAREER_EVIDENCE
    CareerPositionEvidence career_positions_;
    LivestockWorkEvidence livestock_work_;
    FoodWorkEvidence food_work_;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    CarryingEvidence carrying_;
#endif
#endif
    identity::Registry local_names_;
    identity::Registry& names_;
    hall::Record* lifetime_completed_{};
#ifdef PG_EXCEPTIONAL_FALL_PROBE
    EvidenceFile falls_;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    EvidenceFile impact_stock_,disaster_,impact_shelters_;
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    EvidenceFile world_events_;
#endif
#endif
    RegionalStatistics regional_;
    EcologyEvidence ecology_;
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
    ParenthoodPersonalityEvidence personality_events_;
#endif
#ifdef PG_LAB_DISEASE_EVIDENCE
    DiseaseEvidence disease_;
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
    PredatorEvidence predators_;
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    WorkAccidentEvidence work_accidents_;
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    RecoveryEvidence recovery_;
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    ConflictEvidence conflicts_;
    ConflictPulseEvidence conflict_pulses_;
    local_conflict::runtime::Binding conflict_runtime_;
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
    FamilyEvidence family_;
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
    TechnologyToolEvidence technology_tools_;
    ResearchEvidence research_evidence_;
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
    AnimalHarvestEvidence harvest_evidence_;
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
    FarmWorkEvidence farm_work_evidence_;
#endif
    std::size_t deaths_{};
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    EvidenceFile genesis_events_;
    std::uint64_t genesis_seen_{};
    void genesis_event(const integrated::State& s){
        const auto& g=s.garden;const auto& w=s.world;
        if(g.genesis_count!=genesis_seen_+1||g.last_genesis_tick!=w.tick||
           g.last_genesis_id<3||w.next_citizen_id-g.last_genesis_id!=genesis_cohort_size)
            throw std::runtime_error("inconsistent Genesis event receipt");
        for(unsigned i=0;i<genesis_cohort_size;++i){
            const auto* c=live_citizen(w,g.last_genesis_id+i);
            if(!c||!founder_created(*c)||c->genesis_generation_id!=g.last_genesis_id||c->birth_tick!=w.tick)
                throw std::runtime_error("missing created mortal in Genesis receipt");
        }
        genesis_events_<<w.tick<<','<<g.last_genesis_id<<','<<g.genesis_count<<','
                       <<genesis_cohort_size<<','<<(w.tick?"extinction_recovery":"initial_genesis")<<'\n';
        genesis_events_.flush();genesis_seen_=g.genesis_count;
    }
#endif
    std::uint64_t next_id_{3};
    void person(std::ostream& out,const integrated::State& s,const Citizen& c,
                       const char* kind,unsigned cause=0
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                       ,const DeathRecord* death=nullptr
#endif
                       ){
        const auto i=std::size_t(c.y)*width+c.x;
        const auto& cell=s.terrain.cells[i];
        out<<s.world.tick<<','<<kind<<','<<c.id<<','<<c.parent1<<','<<c.parent2<<','
           <<c.guardian_id<<','<<c.birth_tick<<','<<c.x<<','<<c.y<<','<<unsigned(cell.biome)
           <<','<<unsigned(c.health)<<','<<unsigned(c.hunger)<<','<<unsigned(c.thirst)
           <<','<<unsigned(c.fatigue)<<','<<unsigned(c.reproductive_drive)
           <<','<<unsigned(c.action)<<','<<unsigned(c.purpose)<<','<<cause;
        for(auto trait:c.personality)out<<','<<unsigned(trait);
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
        for(auto trait:c.birth_personality)out<<','<<unsigned(trait);
        out<<','<<c.personality_sequence<<','<<c.personality_tick;
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
        out<<','<<unsigned(c.endurance);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
        out<<','<<unsigned(c.perception);
#endif
#ifdef PG_DEPRIVATION_CLOCK_PROBE
        out<<','<<c.food_exposure<<','<<c.water_exposure<<','<<unsigned(c.recovery_ticks);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
        out<<','<<unsigned(c.constitution);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
        out<<','<<unsigned(c.strength);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
        out<<','<<unsigned(c.intelligence);
#endif
#ifdef PG_RPG_MATURATION_PROBE
        out<<','<<maturity_quarters(c,s.world.tick)*25;
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
        for(auto n:c.parental_aptitude)out<<','<<int(n);
        out<<','<<c.childhood_meals;
#endif
#ifdef PG_RPG_AGING_PROBE
        out<<','<<capability_percent(c,s.world.tick,Capability::strength)
           <<','<<capability_percent(c,s.world.tick,Capability::perception)
           <<','<<capability_percent(c,s.world.tick,Capability::intelligence);
#endif
#ifdef PG_MORTAL_APTITUDE_PROBE
        const auto stats=aptitude::mortal_roll(s.world.seed,c.id);
        for(auto stat:stats){out<<',';if(c.id>=3)out<<unsigned(stat);}
#endif
#ifdef PG_MORTAL_FARMING_PROBE
        out<<','<<unsigned(c.farming_lessons);
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
        out<<','<<unsigned(c.carried.food)<<','<<unsigned(c.carried.water)<<','<<c.carried.food_until;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        out<<','<<c.carried.water_source_plus_one<<','<<c.carried.water_source_burden
            <<','<<c.pending_water.tick<<','<<c.pending_water.burden
            <<','<<c.pending_water.tile_plus_one<<','<<c.pending_water.water_before
            <<','<<unsigned(c.pending_water.prevention_faces)<<','<<c.remembered.prey<<','<<c.remembered.prey_until;
#endif
#endif
        #ifdef PG_SKILLS_PROBE
        const auto xp=skills::experience(c.skills,skills::Id::gathering);
        out<<','<<xp<<','<<skills::level(xp);
        #endif
        out<<','<<names_.display(c.id)<<','<<names_.get(c.id).namesake;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        out<<','<<c.genesis_generation_id<<','<<unsigned(c.initial_age_years);
#endif
        pixel_audit::values(out,c);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Only sample rows describe current membership. Birth/death events
        // precede final same-tick jurisdiction reconciliation.
        const auto affiliation=std::string_view(kind)=="sample"?
            polity::membership(s.world,s.sites,s.farms,s.residences,c):polity::Membership{};
        out<<','<<affiliation.polity<<','<<affiliation.anchor<<','<<unsigned(affiliation.source);
        // Reuse the exact device projection; no separate status rules.
        if(std::string_view(kind)=="sample"){
            const auto status=observer::primary_pixel_status(c);
            out<<','<<observer::pixel_status_label(status)<<','
               <<observer::pixel_status_color(status)<<','
               <<unsigned(observer::pixel_conditions(c));
        }else out<<",,,";
        // A committed fatal event belongs only to its actual death row;
        // samples and births never inherit a previous person's event.
        if(death&&death->event_id)
            out<<','<<death->event_id<<','<<death_event_name(death->event_kind);
        else out<<",,";
        out<<','<<unsigned(c.permanent_wound_points);
#endif
        out<<'\n';
    }
public:
    Evidence(const std::string& prefix,const integrated::State& s,const std::string& site,
             identity::Registry* lifetime_names=nullptr,hall::Record* lifetime_completed=nullptr):
        people_(prefix+".pixels.csv"),events_(prefix+".events.csv"),land_(prefix+".land.csv"),
        services_(prefix+".services.csv"),hall_(prefix+".hall.csv"),
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        military_history_(prefix),war_history_(prefix),prospecting_(prefix),
#endif
        building_evidence_(prefix,s),
#ifdef PG_LAB_CAREER_EVIDENCE
        career_positions_(prefix),livestock_work_(prefix),food_work_(prefix),
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        carrying_(prefix,s.wild.raw_hides.baskets),
#endif
#endif
        local_names_(s.world.seed),
        names_(lifetime_names?*lifetime_names:local_names_),lifetime_completed_(lifetime_completed),
        regional_(prefix),ecology_(prefix)
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
        ,personality_events_(prefix)
#endif
#ifdef PG_LAB_DISEASE_EVIDENCE
        ,disease_(prefix)
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
        ,predators_(prefix)
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
        ,work_accidents_(prefix)
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        ,recovery_(prefix)
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
        ,conflicts_(prefix),conflict_pulses_(prefix),conflict_runtime_(&conflicts_,
            [](void* c,const local_conflict::EncounterReceipt* r,std::size_t n) noexcept {
                return static_cast<ConflictEvidence*>(c)->reserve(r,n);
            })
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
        ,family_(prefix)
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        ,technology_tools_(prefix),research_evidence_(prefix)
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
        ,harvest_evidence_(prefix)
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
        ,farm_work_evidence_(prefix)
#endif
        {
#ifdef PG_EXCEPTIONAL_FALL_PROBE
        falls_.open(prefix+".falls.csv");
        falls_.exceptions(std::ios::badbit|std::ios::failbit);
        falls_<<"tick,kind,x,y,meteoritic_iron_delivered,food_lost,wood_lost\n";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        impact_stock_.open(prefix+".impact-stock.csv");
        impact_stock_.exceptions(std::ios::badbit|std::ios::failbit);
        impact_stock_<<"tick,tile,protected,food_before,food_after,wood_before,wood_after,forage_before,forage_after\n";
        impact_shelters_.open(prefix+".impact-shelters.csv");
        impact_shelters_.exceptions(std::ios::badbit|std::ios::failbit);
        impact_shelters_<<"tick,building_id,slot,tile,before,after,wear_before,wear_after\n";
        disaster_.open(prefix+".disaster.csv");
        disaster_.exceptions(std::ios::badbit|std::ios::failbit);
        disaster_<<"tick,pixel_id,x,y,protected,roll,health_before,health_after\n";
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
        world_events_.open(prefix+".world-events.csv");
        world_events_.exceptions(std::ios::badbit|std::ios::failbit);
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
        full_engine::write_spectrum_event_header(world_events_);
#else
        world_events_<<"year,tick,event,roll,faces,natural_food_growth_percent,headline,selected_candidate,enabled,water_recharge_percent,wood_growth_percent,meteor_severity,fish_birth_request_percent,wildlife_birth_request_percent,duration_years,expires_tick,disease_exposure_percent,winter_forage_percent,summer_evaporation_percent,livestock_birth_request_percent\n";
#endif
#endif
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        food_stocks_.open(prefix+".food-stocks.csv");
        food_stocks_.exceptions(std::ios::badbit|std::ios::failbit);
        food_stock_header(food_stocks_);
        enclosure_stocks_.open(prefix+".enclosure-stocks.csv");
        enclosure_stocks_.exceptions(std::ios::badbit|std::ios::failbit);
        enclosure_stock_header(enclosure_stocks_);
        polity_history_.open(prefix);
        council_events_.open(prefix+".food-council.csv");
        council_events_.exceptions(std::ios::badbit|std::ios::failbit);
        council_events_<<"tick,event,chair_id,since,formed,ended,coordinated,last_work_tick,last_worker_id,last_work_chair_id,field_index,task_id,site_slot,store_id,field_mask,last_work_store_id,council_slot,mandate_since,mandate_last_decision\n";
        // The constructor's existing snapshot writes the initial boundary.
#endif
        if(bool(lifetime_names)!=bool(lifetime_completed))
            throw std::runtime_error("incomplete lifetime evidence owner");
        if(lifetime_names){
            if(!names_.covers(s.world.seed,s.world.next_citizen_id))
                throw std::runtime_error("lifetime identity cursor mismatch");
        }else names_.rebuild(s.world);
        next_id_=s.world.next_citizen_id;deaths_=s.world.archive_count;
        for(auto* f:{&people_,&events_,&land_,&services_,&hall_})f->exceptions(std::ios::badbit|std::ios::failbit);
        people_<<"tick,event,pixel_id,parent1,parent2,guardian,birth_tick,x,y,biome,health,hunger,thirst,fatigue,reproductive_drive,action,purpose,death_cause,curiosity,diligence,compassion,creativity,sociability,risk_tolerance";
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
        people_<<",birth_curiosity,birth_diligence,birth_compassion,birth_creativity,birth_sociability,birth_risk_tolerance,personality_sequence,personality_tick";
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
        people_<<",endurance";
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
        people_<<",perception";
#endif
#ifdef PG_DEPRIVATION_CLOCK_PROBE
        people_<<",food_exposure,water_exposure,recovery_ticks";
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
        people_<<",constitution";
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
        people_<<",strength";
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
        people_<<",intelligence";
#endif
#ifdef PG_RPG_MATURATION_PROBE
        people_<<",maturity_percent";
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
        people_<<",parent_endurance,parent_perception,parent_constitution,parent_strength,parent_intelligence,childhood_meals";
#endif
#ifdef PG_RPG_AGING_PROBE
        people_<<",physical_age_percent,perception_age_percent,intelligence_age_percent";
#endif
#ifdef PG_MORTAL_APTITUDE_PROBE
        people_<<",STR,DEX,CON,INT,WIS,CHA";
#endif
#ifdef PG_MORTAL_FARMING_PROBE
        people_<<",farming_lessons_mask";
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
        people_<<",carried_food,carried_water,carried_food_expiry";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        people_<<",carried_water_source_plus_one,carried_water_source_burden,pending_water_tick,pending_water_burden,pending_water_tile_plus_one,pending_water_before,pending_water_prevention,remembered_prey_tile_plus_one,remembered_prey_expiry";
#endif
#endif
#ifdef PG_SKILLS_PROBE
        people_<<",gathering_xp,gathering_level";
#endif
        people_<<",name_v1,namesake_parent_id";
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        people_<<",genesis_generation_id,initial_age_years";
        genesis_events_.open(prefix+".genesis-events.csv");
        genesis_events_.exceptions(std::ios::badbit|std::ios::failbit);
        genesis_events_<<"tick,generation_id,generation_number,created,reason\n";
        genesis_seen_=s.world.tick?s.garden.genesis_count:0;
#endif
        pixel_audit::header(people_);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        people_<<",polity_id,polity_anchor_id,polity_source,observer_status,observer_rgb565,observer_condition_flags,death_event_id,death_event_kind,permanent_wound_points";
#endif
        people_<<'\n';
        events_<<"tick,event_kind,technology,pixel_id,name_v1,technology_name\n";
        hall_<<hall::header;
        services_<<"tick,completed_sites,huts,fields,cooked_meals,cooking_fuel,cooking_relief,shelter_extra_health,stored_food,food_deposited,food_withdrawn,food_spoiled,care_withdrawals,crop_harvests,crop_food,crop_water,crop_distributed,irrigation_water,managed_animals,livestock_meat,fodder_balance,manure_applied";
#ifdef PG_MORTAL_FARMING_PROBE
        services_<<",mortal_farm_tasks,observed_farm_lessons";
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
        services_<<",portable_food,portable_water,portable_gathered_food,portable_gathered_water,portable_consumed_food,portable_consumed_water,portable_shared_food,portable_shared_water,portable_spoiled_food,portable_dead_food,portable_dead_water";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        services_<<",portable_community_ration_food,portable_external_dead_food";
#endif
#endif
#ifdef PG_RESERVE_GOAL_PROBE
        services_<<",reserve_target,reserve_refilling";
#endif
#ifdef PG_FOOD_DRYING_PROBE
        services_<<",drying_pending,dried_food,drying_fuel,drying_failed";
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
        services_<<",seed_delivered";
#endif
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        services_<<",manure_feed,manure_produced,manure_stored,manure_carried,manure_lost,pollution_recovered,pollution_burden,polluted_tiles,barter_exchanges,barter_units,barter_last_tick,trade_exchanges,trade_units,trade_last_tick,trade_last_source,trade_last_destination,trade_last_source_chair,trade_last_destination_chair,trade_last_source_slot,trade_last_destination_slot,trade_last_field_index";
        for(unsigned i=0;i<food_barter::pair_count;++i)
            services_<<",trade_pair_"<<i<<"_first,trade_pair_"<<i<<"_second,trade_pair_"<<i
                <<"_exchanges,trade_pair_"<<i<<"_units,trade_pair_"<<i<<"_last_tick"
                <<",trade_pair_"<<i<<"_first_chair,trade_pair_"<<i<<"_second_chair";
#endif
        services_<<'\n';
        land_<<"x,y,elevation,moisture,biome,food,water,wood,stone,mineral,ore_units,founder_spawn";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        land_<<",surface,water_body_id";
#endif
        land_<<'\n';
        for(std::size_t i=0;i<s.world.tiles.size();++i){
            const auto& c=s.terrain.cells[i];const auto& t=s.world.tiles[i];
            const auto& d=s.minerals.deposits[i];
            land_<<i%width<<','<<i/width<<','<<unsigned(c.elevation)<<','<<unsigned(c.moisture)
                 <<','<<unsigned(c.biome)<<','<<t.food<<','<<t.water<<','<<t.wood<<','<<t.stone
                 <<','<<unsigned(d.kind)<<','<<d.remaining<<','
                 <<(i==s.founding.report.spawn_a?1:i==s.founding.report.spawn_b?2:0);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            land_<<','<<unsigned(t.surface)<<','<<t.water_body_id;
#endif
            land_<<'\n';
        }
        land_.flush();
        std::cerr<<"LAB_GEOGRAPHY site="<<site<<" map_hash="<<terrain_probe::fingerprint(s.terrain)
                 <<" spawn_a="<<s.founding.report.spawn_a<<" spawn_b="<<s.founding.report.spawn_b<<'\n';
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        if(!s.world.tick){
            genesis_event(s);
            for(std::size_t i=0;i<s.world.descendant_count;++i)
                person(people_,s,s.world.descendants[i],"creation");
        }
#endif
        snapshot(s);
    }
    void step(const integrated::Simulation& sim){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        military_history_.drain();
#endif
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
        personality_events_.reconcile(sim.state().world,next_id_
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,&sim.observation().disaster,war_history_.pending()
#endif
            );
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        war_history_.drain(sim.state().world.seed,sim.state().world.tick);
        prospecting_.drain();
#endif
#ifdef PG_LAB_DISEASE_EVIDENCE
        disease_.drain();
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
        predators_.drain();
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
        work_accidents_.drain();
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        recovery_.drain();
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
        conflicts_.drain();
        conflict_pulses_.drain(sim.state().world.tick,conflict_runtime_.pulse());
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
        family_.drain();
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        technology_tools_.drain();
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
        harvest_evidence_.drain();
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
        farm_work_evidence_.drain();
#endif
        const auto& s=sim.state();const auto& w=s.world;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        if(s.garden.genesis_count!=genesis_seen_)genesis_event(s);
#endif
        // Every new identity receives a birth record or a fatal-birth death
        // record even if no periodic sample occurs during its lifetime.
        for(auto id=next_id_;id<w.next_citizen_id;++id){
            if(const auto* c=live_citizen(w,id)){
                names_.add(*c);person(people_,s,*c,founder_created(*c)?"creation":"birth");
            }else{
                // Fatal births still have a real identity in the new death records.
                const Citizen* dead=nullptr;
                for(std::size_t i=deaths_;i<w.archive_count;++i)
                    if(w.archive[i].citizen.id==id){dead=&w.archive[i].citizen;break;}
                if(!dead)throw std::runtime_error("missing new Pixel identity");
                names_.add(*dead);
            }
        }
        for(std::size_t i=deaths_;i<w.archive_count;++i){
            const auto& d=w.archive[i];
            person(people_,s,d.citizen,"death",unsigned(d.cause)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                ,&d
#endif
                );
            if(lifetime_completed_)hall::consider(*lifetime_completed_,d.citizen,d.death_tick);
        }
        next_id_=w.next_citizen_id;deaths_=w.archive_count;
#ifdef PG_EXCEPTIONAL_FALL_PROBE
 #ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
        if(full_engine::write_spectrum_event(world_events_,w,s.falls))world_events_.flush();
#else
        const auto& annual=s.falls.scheduled;
        if(annual.year&&annual.tick==w.tick&&s.falls.evaluated_year==annual.year){
            const auto& chosen=annual_world::selected(annual.roll);
            const auto& applied=annual_world::effective(annual.roll);
            world_events_<<annual.year<<','<<annual.tick<<','<<annual_world::name(annual)
                         <<','<<annual.roll+1<<','<<annual_world::faces<<','<<applied.food<<','
                         <<annual_world::headline(w.seed,annual)<<','<<chosen.id<<','<<chosen.enabled
                         <<','<<applied.water<<','<<applied.wood<<','<<unsigned(annual.severity)<<','<<applied.fish_births<<','<<applied.wild_births<<','<<applied.duration_years<<','<<annual_world::expiry_tick(annual)<<','<<applied.disease_exposure<<','<<applied.winter_forage<<','<<applied.summer_evaporation<<','<<applied.livestock_births<<'\n';
            world_events_.flush();
        }
#endif
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto& disaster=sim.observation().disaster;
        if(disaster.tick){
            if(disaster.tick!=w.tick||disaster.size>disaster.rows.size())
                throw std::runtime_error("invalid disaster evidence batch");
            for(std::size_t i=0;i<disaster.size;++i){
                const auto& row=disaster.rows[i];
                disaster_<<disaster.tick<<','<<row.id<<','<<row.x<<','<<row.y<<','
                    <<unsigned(row.protected_target)<<','<<row.roll<<','
                    <<unsigned(row.before)<<','<<unsigned(row.after)<<'\n';
            }
            disaster_.flush();
        }
#endif
        const auto& fall=sim.observation().fall;
        if(fall.kind!=exceptional::Kind::none){
            falls_<<fall.tick<<','<<unsigned(fall.kind)<<','<<fall.tile%width<<','<<fall.tile/width
                  <<','<<fall.delivered<<','<<fall.food_lost<<','<<fall.wood_lost<<'\n';
            falls_.flush();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(fall.impact.size>fall.impact.rows.size())
                throw std::runtime_error("invalid impact evidence prefix");
            for(unsigned i=0;i<fall.impact.size;++i){
                const auto& row=fall.impact.rows[i];
                impact_stock_<<fall.tick<<','<<row.tile<<','<<unsigned(row.protected_tile)
                    <<','<<row.food_before<<','<<row.food_after
                    <<','<<row.wood_before<<','<<row.wood_after
                    <<','<<row.forage_before<<','<<row.forage_after<<'\n';
            }
            const auto& environment=sim.observation().environment;
            if(environment.tick!=fall.tick||environment.size>environment.rows.size())
                throw std::runtime_error("missing actual environmental impact batch");
            for(unsigned i=0;i<environment.size;++i){
                const auto& row=environment.rows[i];
                impact_shelters_<<environment.tick<<','<<row.building<<','<<row.slot<<','<<row.tile
                    <<','<<row.before<<','<<row.after<<','<<row.wear_before<<','<<row.wear_after<<'\n';
            }
            impact_stock_.flush();impact_shelters_.flush();
#endif
        }
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        research_evidence_.drain(events_,names_);
#else
        const auto& e=sim.observation().discovery_event;
        if(e.kind!=discovery::EventKind::none)
            events_<<w.tick<<','<<unsigned(e.kind)<<','<<unsigned(e.tech)<<','<<e.founder<<','<<names_.display(e.founder)<<','<<discovery::rules.at(e.tech).name<<'\n';
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(unsigned i=0;i<construction::store_count;++i){
            const auto& council=food_council::at(s.farms,i);
            const auto& previous=previous_councils_[i];
            if(council.formed!=previous.formed||council.ended!=previous.ended||
               council.coordinated!=previous.coordinated||
               council.store!=previous.store||council.fields!=previous.fields||
               council.mandate_since!=previous.mandate_since||
               council.mandate_last_decision!=previous.mandate_last_decision)council_event(s,"change",i);
        }
        polity_history_.observe(s,false);
#endif
        building_evidence_.step(sim);
#ifdef PG_LAB_CAREER_EVIDENCE
        career_positions_.drain();livestock_work_.drain();food_work_.drain();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        carrying_.drain(s.wild.raw_hides.baskets,w.tick);
#endif
#endif
    }
    void snapshot(const integrated::State& s){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        for(unsigned i=0;i<construction::store_count;++i)council_event(s,"boundary",i);
        council_events_.flush();
        polity_history_.observe(s,true);
        food_stock_snapshot(food_stocks_,s);food_stocks_.flush();
        prospecting_.snapshot(s.world.tick,s.minerals);
        enclosure_stock_snapshot(enclosure_stocks_,s);enclosure_stocks_.flush();
#endif
        hall::snapshot(hall_,s.world,s.knowledge,names_,
                       lifetime_completed_?*lifetime_completed_:hall::Record{});hall_.flush();
        building_evidence_.snapshot(s);
#ifdef PG_LAB_CAREER_EVIDENCE
        career_positions_.flush();livestock_work_.flush();food_work_.flush();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        carrying_.snapshot(s.wild.raw_hides.baskets,s.world.tick);
#endif
#endif
        regional_.sample(s);
        ecology_.sample(s);
        for(const auto& c:s.world.founders)person(people_,s,c,"sample");
        for(std::size_t i=0;i<s.world.descendant_count;++i)
            person(people_,s,s.world.descendants[i],"sample");
        std::uint64_t crop_food=0,crop_water=0,crop_distributed=0;
        for(const auto& crop:s.farms.crops){
            crop_food+=crop.food;crop_water+=crop.water;crop_distributed+=crop.distributed;
        }
        services_<<s.world.tick<<','<<construction::completed(s.sites)<<','
                 <<construction::completed_huts(s.sites)<<','<<multi_field::completed(s.sites)<<','
                 <<s.cooked.meals<<','<<s.cooked.wood<<','<<s.cooked.relief<<','
                 <<s.sheltered.extra_recovery<<','<<storage::total(s.reserve,&storage::LocalState::balance)<<','<<storage::total(s.reserve,&storage::LocalState::deposited)
                 <<','<<storage::total(s.reserve,&storage::LocalState::withdrawn)<<','<<storage::total(s.reserve,&storage::LocalState::spoiled)<<','<<storage::total(s.reserve,&storage::LocalState::assisted)
                 <<','<<multi_field::harvests(s.farms)<<','<<crop_food<<','<<crop_water<<','<<crop_distributed
                 <<','<<s.water.water<<','<<livestock::population(s.animals)<<','<<livestock::meat_produced(s.animals)
                 <<','<<livestock::fodder_balance(s.animals)<<','<<s.animals.organic.applied;
#ifdef PG_MORTAL_FARMING_PROBE
        std::uint64_t mortal_tasks=0,lessons=0;
        for(const auto& crop:s.farms.crops){mortal_tasks+=crop.mortal_tasks;lessons+=crop.observed_lessons;}
        services_<<','<<mortal_tasks<<','<<lessons;
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
        const auto h=portable::holdings(s.world);const auto& p=s.world.supplies;
        services_<<','<<h.food<<','<<h.water<<','<<p.gathered_food<<','<<p.gathered_water
                 <<','<<p.consumed_food<<','<<p.consumed_water<<','<<p.shared_food<<','<<p.shared_water
                 <<','<<p.spoiled_food<<','<<h.dead_food<<','<<h.dead_water;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        services_<<','<<p.community_ration_food
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
            <<','<<p.external_dead_food
#else
            <<",0"
#endif
            ;
#endif
#endif
#ifdef PG_RESERVE_GOAL_PROBE
        services_<<','<<storage::total(s.reserve,&storage::LocalState::target)<<','<<([&](){
             for(unsigned i=0;i<construction::store_count;++i){
                 if(storage::local_state(s.reserve,i).refilling)return true;
             }
             return false;
         }());
#endif
#ifdef PG_FOOD_DRYING_PROBE
        services_<<','<<storage::total_pending(s.reserve)<<','<<storage::total(s.reserve,&storage::LocalState::dried)<<','<<storage::total(s.reserve,&storage::LocalState::drying_fuel)<<','<<storage::total(s.reserve,&storage::LocalState::drying_failed);
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
        std::uint64_t seed_delivered=0;
        for(const auto& crop:s.farms.crops)seed_delivered+=crop.seed_delivered;
        services_<<','<<seed_delivered;
#endif
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto& organic=s.animals.organic;
        services_<<','<<organic.feed<<','<<organic.produced<<','<<manure::stored(organic)
                 <<','<<manure::cargo::total(organic.cargoes)
                 <<','<<organic.lost;
        if(!pollution::valid(organic.pollution,organic.lost))
            throw std::runtime_error("invalid organic pollution stock");
        std::size_t polluted=0;
        for(auto n:organic.pollution.burden)polluted+=n!=0;
        services_<<','<<organic.pollution.recovered
                 <<','<<organic.lost-organic.pollution.recovered<<','<<polluted;
        const auto& market=s.farms.market;
        services_<<','<<market.exchanges<<','<<market.units<<','<<market.last_tick
            <<','<<market.negotiated<<','<<market.negotiated_units<<','<<market.last_negotiated
            <<','<<market.last_authority.source<<','<<market.last_authority.destination
            <<','<<market.last_authority.source_chair<<','<<market.last_authority.destination_chair
            <<','<<market.last_authority.source_slot<<','<<market.last_authority.destination_slot
            <<','<<market.last_authority.field_slot;
        for(const auto& pair:market.relations)
            services_<<','<<pair.first<<','<<pair.second<<','<<pair.exchanges<<','<<pair.units<<','<<pair.last_tick
                <<','<<pair.first_chair<<','<<pair.second_chair;
#endif
        services_<<'\n';
        people_.flush();events_.flush();services_.flush();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        military_history_.flush();war_history_.flush();prospecting_.flush();
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        genesis_events_.flush();
#endif
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
        personality_events_.flush();
#endif
#ifdef PG_LAB_DISEASE_EVIDENCE
        disease_.flush();
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
        predators_.flush();
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
        work_accidents_.flush();
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        recovery_.flush();
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
        conflicts_.flush();
        conflict_pulses_.flush();
#endif
#ifdef PG_LAB_FAMILY_EVIDENCE
        family_.flush();
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        technology_tools_.flush();
        research_evidence_.flush();
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
        harvest_evidence_.flush();
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
        farm_work_evidence_.flush();
#endif
    }
};
}
