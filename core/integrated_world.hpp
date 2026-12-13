#pragma once
#include "integrated_profile.hpp"
#if defined(PG_HOUSING_OCCUPANCY_PROBE) && !defined(PG_BUILDING_UPKEEP_PROBE)
#error "Housing occupancy requires qualified building upkeep state"
#endif
#ifdef PG_HOUSING_OCCUPANCY_PROBE
#include "housing_occupancy.hpp"
#endif
#if defined(PG_LAB_THERMAL_EXPERIMENT) && defined(PG_HOUSING_OCCUPANCY_PROBE)
#include "thermal_shelter.hpp"
#endif
#if defined(PG_BUILDING_UPKEEP_PROBE) && !defined(PG_SHELTER_CONDITION_PROBE)
#error "Building upkeep requires shelter condition"
#endif
#ifdef PG_EXCEPTIONAL_FALL_PROBE
#include "exceptional_fall.hpp"
#endif
#ifdef PG_SHELTER_CONDITION_PROBE
#include "shelter_condition.hpp"
#endif
#include "world_step.hpp"
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
#include "workplace_review.hpp"
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "polity_membership.hpp"
#include "military_equipment.hpp"
#include "military_admission.hpp"
#include "military_war_runtime.hpp"
#include "spectrum_disaster.hpp"
#include "spectrum_environment.hpp"
#include "material_tool_custody_validation.hpp"
#endif
#include "founder_policy.hpp"
#ifdef PG_GARDEN_SANCTUARY_PROBE
#include "garden_runtime.hpp"
#endif
namespace genesis::integrated { class Simulation; }
namespace genesis::world_step {
template<class Validate>
bool step(integrated::Simulation& sim,std::uint64_t cadence,const Validate& validate) noexcept;
bool step(integrated::Simulation& sim,std::uint64_t cadence) noexcept;
inline Rules persistable_laws(std::uint64_t cadence) noexcept {
    Rules laws{persistable_rules_id,0,cadence};
    // Bits name the integrated profile. They are recorded, not switched:
    // each one changes a struct layout or pulls a header the other profile
    // does not compile, so one binary cannot turn it off.
#ifdef PG_HOUSING_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<0;
#endif
#ifdef PG_AGRICULTURE_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<1;
#endif
#ifdef PG_IRRIGATION_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<2;
#endif
#ifdef PG_MULTI_FIELD_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<3;
#endif
#ifdef PG_CROP_LOSS_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<4;
#endif
#ifdef PG_LIVESTOCK_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<5;
#endif
#ifdef PG_SOIL_FERTILITY_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<6;
#endif
#ifdef PG_MANURE_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<7;
#endif
#ifdef PG_FATIGUE_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<8;
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<9;
#endif
#ifdef PG_LAB_PRIMITIVE_MORTALITY
    laws.mechanic_bits|=std::uint64_t{1}<<10;
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<11;
#endif
#ifdef PG_PHYSICAL_SURFACE_PROBE
    laws.mechanic_bits|=std::uint64_t{1}<<12;
#endif
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<13;
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<14;
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<15;
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<16;
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<17;
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<18;
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    laws.mechanic_bits|=std::uint64_t{1}<<19;
#endif
    return laws;
}
// Zero is the explicit legacy decoder sentinel. A populated record must
// match the compiled mechanics and the state's own cadence, not merely id.
inline bool compatible_persistable_laws(const Rules& laws,std::uint64_t cadence) noexcept {
    if(!laws.id) return !laws.mechanic_bits&&!laws.cadence;
    const auto expected=persistable_laws(cadence);
    return laws.id==expected.id&&laws.mechanic_bits==expected.mechanic_bits&&
           laws.cadence==expected.cadence;
}
}
namespace genesis::integrated {
// Own each existing subsystem exactly once; no new simulation rules.
// This is the disposable integration candidate, not a save format.
struct State {
    World world{};
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    injury::runtime::Registry wounds{};
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    garden::State garden{};
#endif
#ifdef PG_EXCEPTIONAL_FALL_PROBE
    exceptional::State falls{};
#endif
    terrain_probe::State terrain{};
    terrain_resources::State minerals{};
    hydrology::State drainage{};
    wildlife::Wildlife wild{};
    freshwater::State fish{};
    discovery::State knowledge{};
    construction::State sites{};
    storage::State reserve{};
    cooking::State cooked{};
    shelter::State sheltered{};
#ifdef PG_SHELTER_CONDITION_PROBE
    infrastructure::Shelters shelter_conditions{};
#ifdef PG_BUILDING_UPKEEP_PROBE
    infrastructure::Upkeep upkeep{};
#endif
#endif
    settlement::State home{};
#ifdef PG_HOUSING_OCCUPANCY_PROBE
    housing::State residences{};
#endif
    multi_field::State farms{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    military::equipment::Book military_equipment{};
#endif
    irrigation::State water{};
    livestock::State animals{};
    wildlife::Totals ecology{};
    world_admission::Selection founding{};
    std::uint64_t initial_wild{},cadence{};
    // Not serialized. The checkpoint bytes stay the rules-1 codec.
    world_step::Rules laws{};
};
struct Observation {
    Production production{};
#ifdef PG_EXCEPTIONAL_FALL_PROBE
    exceptional::Event fall{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    spectrum_disaster::Batch disaster{};
    spectrum_environment::Batch environment{};
#endif
#endif
    discovery::Event discovery_event{};
    construction::Event construction_event{};
};
// Expensive cross-system boundary audit; not an extra per-tick scan.
// A valid running world may have zero fish or animals.
template<class PopulationValidator>
inline bool valid_with_population(const State& s,const PopulationValidator& population) {
    // Semantic validation precedes hydrology and all biome-indexed operations.
    if(!terrain_probe::valid(s.terrain)) return false;
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    if(!injury::runtime::valid(s.wounds,s.world))return false;
#endif
    if(!s.founding.accepted||!s.founding.report.accepted||!s.founding.report.valid_data||
       !s.founding.attempts||s.founding.attempts>world_admission::max_attempts||
       s.founding.report.spawn_a>=s.world.tiles.size()||
       s.founding.report.spawn_b>=s.world.tiles.size()||
       (s.world.tick&&!s.cadence)||s.world.seed!=s.founding.accepted_seed||
       !population(s.world)||!hydrology::valid(s.drainage,s.terrain)||
       !terrain_resources::valid(s.minerals)||!wildlife::valid(s.wild)||
       !freshwater::valid_for_world(s.fish,s.world,s.drainage)||!multi_field::valid(s.farms)||
       !livestock::valid(s.animals)) return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(!terrain_surface::valid(s.world,s.terrain,s.drainage))return false;
    const auto founder_a=std::size_t(s.world.founders[0].y)*width+s.world.founders[0].x;
    const auto founder_b=std::size_t(s.world.founders[1].y)*width+s.world.founders[1].x;
    if(!terrain_surface::land(s.world,s.founding.report.spawn_a)||
       !terrain_surface::land(s.world,s.founding.report.spawn_b)||
       !terrain_surface::land(s.world,founder_a)||!terrain_surface::land(s.world,founder_b))return false;
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    if(!garden::valid_for_world(s.world,s.garden))return false;
#endif
    #ifdef PG_PORTABLE_SUPPLIES_PROBE
    if(!portable::valid_ledger(s.world))return false;
    #endif
    if(!storage::valid_sites(s.reserve,s.sites)||!cooking::valid(s.cooked)||
       !settlement::valid(s.home)||!irrigation::valid(s.water)) return false;
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
    for(const auto& tool:s.sites.implements)if(!construction::tools::valid(tool))return false;
#endif
    const auto tick=s.world.tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!storage::valid_seasonal(s.world,s.reserve,s.sites)||!military::admission::valid_custody(s.world,s.military_equipment)||
       s.military_equipment.manufactured!=s.wild.raw_hides.equipment_made)return false;
#endif
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    if(!hides::valid(s.wild.raw_hides,tick))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A balanced tool ledger alone cannot certify the named Pixel exists,
    // occupies the local workshop, or holds only one physical tool.
    if(!material_tools::custodians_match_world(s.wild.raw_hides.tools,s.world))
        return false;
#endif
    std::uint64_t expected_hides=0;
    for(unsigned k=0;k<wildlife::species_count;++k)
        if(!hides::add_expected(expected_hides,s.ecology.by_species[k].hunted,hides::yield[k]))return false;
    for(unsigned i=0;i<construction::enclosure_count;++i)
        for(unsigned k=0;k<livestock::species.size();++k)
            if(!hides::add_expected(expected_hides,livestock::local_state(s.animals,i).groups[k].harvested,
                                    hides::yield[livestock::species[k]]))return false;
    if(s.wild.raw_hides.produced!=expected_hides)return false;
#endif
#ifdef PG_EXCEPTIONAL_FALL_PROBE
    if(!exceptional::valid(s.falls,tick))return false;
#endif
#ifdef PG_SHELTER_CONDITION_PROBE
    if(!infrastructure::valid_shelters(s.shelter_conditions,s.sites,tick))return false;
#ifdef PG_BUILDING_UPKEEP_PROBE
    if(!infrastructure::valid_upkeep(s.world,s.upkeep,s.shelter_conditions)||
       !infrastructure::valid_responsibilities(s.world,s.knowledge,s.sites,s.shelter_conditions,s.upkeep.roles))return false;
#endif
#endif
    #ifdef PG_HOUSING_OCCUPANCY_PROBE
    if(!housing::valid(s.world,s.sites,s.shelter_conditions,s.residences))return false;
    #endif
    const auto& k=s.knowledge;
    if(!discovery::valid_knowledge(k.known[0])||!discovery::valid_knowledge(k.known[1])||
       k.job.tech>=discovery::tech_count||
       k.job.work>discovery::work_required||
       (k.job.active&&k.job.work>=discovery::work_required)||
       k.job.last_work_tick>tick||k.last_opportunity>tick||k.last_teaching>tick||
       k.attempts!=k.successes+k.failures+k.abandoned+
#ifdef PG_D1000_RESEARCH_PROBE
       discovery::active_experiments(k)
#else
       unsigned(k.job.active)
#endif
       ) return false;
#ifdef PG_D1000_RESEARCH_PROBE
    if(k.job.owner!=0||!discovery::records_valid(s.world,k)||
       !discovery::founder_archive_valid(k)) return false;
    for(const auto& r:k.first)
        if((r.founder&&!founder_policy::is_mortal(r.founder))||r.tick>tick||bool(r.tick)!=bool(r.founder)) return false;
#else
    if(k.job.owner>=2) return false;
    for(const auto& r:k.first) if(r.founder>2||r.tick>tick||bool(r.tick)!=bool(r.founder)) return false;
#endif
    [[maybe_unused]] unsigned building=0;
    for(unsigned i=0;i<construction::site_count;++i) {
        const auto& site=s.sites.sites[i];
        if(unsigned(site.stage)>unsigned(construction::Stage::abandoned)||
           site.tile>=s.world.tiles.size()||site.owner>=2||
#ifdef PG_PHYSICAL_SURFACE_PROBE
           (site.stage!=construction::Stage::empty&&!terrain_surface::land(s.world,site.tile))||
#endif

           site.work>construction::blueprints[construction::kind_at(i)].work||
           site.started>tick||site.finished>tick||site.last_work>tick) return false;
        building+=site.stage==construction::Stage::building;
        if(site.stage==construction::Stage::building&&
           site.work>=construction::blueprints[construction::kind_at(i)].work) return false;
#ifdef PG_D1000_RESEARCH_PROBE
        if(site.builder&&(!founder_policy::is_mortal(site.builder)||
           site.stage!=construction::Stage::building||!live_citizen(s.world,site.builder))) return false;
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
        if(!construction::tools::valid(site.implement)) return false;
#endif
#endif
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!construction::distinct_projects(s.sites)||s.sites.pending_builder||
       !livestock::valid_sites(s.world,s.sites,s.animals))return false;
    if(s.water.last_transfer>tick||s.animals.last_pulse>tick||
#else
    if(building>1||s.water.last_transfer>tick||s.animals.last_pulse>tick||
#endif
       s.fish.last_pulse>tick) return false;
    std::uint64_t amended=0;
    for(const auto& crop:s.farms.crops) {
        if(crop.last_work>tick||crop.dry_since>tick||crop.nutrients.last_recovery>tick) return false;
        amended+=crop.nutrients.amended;
    }
    if(s.animals.organic.applied>UINT64_MAX/manure::nutrient_value||
       amended!=s.animals.organic.applied*manure::nutrient_value) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!manure::valid_carrier(s.world,s.animals.organic)||
       !career_support::valid_windows(s.world,s.sites,s.farms,s.reserve)||
       !food_council::valid_all(s.farms,tick)||!food_barter::valid(s.farms.market,tick)||
       !polity_hostility::valid(s.farms.hostility,tick)||
       !food_council::matches_all(s.farms,food_council::jurisdictions(
           s.world,s.knowledge,s.sites,s.farms,&s.garden.sanctuary)))return false;
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    for(unsigned i=1;i<construction::store_count;++i)
        if(!workplace_responsibility::valid(s.world,s.knowledge,s.sites.sites[construction::store_slot(i)],
            multi_field::store_position(s.farms,i),career::registry::Role::storekeeper))return false;
    for(unsigned i=1;i<construction::enclosure_count;++i)
        if(!workplace_responsibility::valid(s.world,s.knowledge,s.sites.sites[construction::enclosure_slot(i)],
            multi_field::herder_position(s.farms,i),career::registry::Role::livestock_handler))return false;
    if(!multi_field::unique_primary(s.farms)||
       !farm_responsibility::valid(s.world,s.knowledge,s.sites,s.farms.roles)||
       !workplace_responsibility::valid(s.world,s.knowledge,s.sites.sites[construction::store],
           s.farms.storekeeper,career::registry::Role::storekeeper)||
       !workplace_responsibility::valid(s.world,s.knowledge,s.sites.sites[construction::enclosure],
           s.farms.herder,career::registry::Role::livestock_handler))return false;
#endif
    std::uint64_t meat=0;
    for(std::size_t i=0;i<s.world.tiles.size();++i) {
        meat+=s.wild.tiles[i].meat;
    }
    return s.initial_wild+s.ecology.births==wildlife::population(s.wild)+
               s.ecology.deaths+livestock::captures(s.animals)&&
           s.ecology.meat_created+livestock::meat_produced(s.animals)==
               meat+s.ecology.meals+s.ecology.spoiled;
}
// The existing checkpoint and simulation paths retain the strict legacy
// validator. External history can only be admitted by a future transaction.
inline bool valid(const State& s) noexcept {
    return valid_with_population(s,valid_population);
}
class Simulation {
    State state_{};
    regional_weather::Cache climate_{0};
    Observation observation_{};
    bool attempted_{},ready_{},external_history_{};
public:
#ifdef PG_ELECROW_GENESIS_TRIAL
    __attribute__((noinline)) Simulation() noexcept {}
#else
    Simulation()=default;
#endif
    Simulation(const Simulation&)=delete;
    Simulation& operator=(const Simulation&)=delete;
    // Explicit one-shot creation; even at tick zero cannot overwrite an
    // admitted world. Failed scratch instances cannot advance.
    bool create(std::uint64_t seed,unsigned attempts=world_admission::max_attempts) noexcept {
        if(attempted_) return false;
        attempted_=true;
        auto& s=state_;
        s.founding=world_admission::generate_candidate(s.world,s.terrain,s.minerals,s.wild,
                      s.fish,seed,attempts,&s.drainage);
        if(!s.founding.accepted) return false;
#ifdef PG_GARDEN_SANCTUARY_PROBE
        if(!garden::initialize_integrated_sanctuary(s.world,s.garden))return false;
#endif
        s.initial_wild=wildlife::population(s.wild);
        climate_=regional_weather::Cache{s.world.seed};
        ready_=valid(s);
        if(ready_) s.laws=world_step::persistable_laws(0);
        return ready_;
    }
    // Bind the experiment cadence before the first tick so the initial world
    // can be checkpointed without advancing RNG or simulation state.
    bool configure_cadence(std::uint64_t cadence) noexcept {
        if(!ready_||!cadence||state_.world.tick||state_.cadence||external_history_)return false;
        state_.cadence=cadence;
        state_.laws=world_step::persistable_laws(cadence);
        return world_step::compatible_persistable_laws(state_.laws,cadence)&&valid(state_);
    }
    // Restore only into a fresh owner after full decoded-state validation.
    // Never regenerate terrain, reset a ready world or re-seed its streams.
    bool restore(const State& s,const Observation& o) noexcept {
        if(attempted_) return false;
        attempted_=true;
        if(!world_step::compatible_persistable_laws(s.laws,s.cadence)||!valid(s)) return false;
#if defined(PG_LAB_SPARSE_RESEARCH_EXPERIMENT) || defined(PG_LAB_RECOVERY_RUNTIME_EXPERIMENT)
        try {state_=s;}catch(const std::exception&){return false;}
        observation_=o;
#else
        state_=s;observation_=o;
#endif
        state_.laws=world_step::persistable_laws(state_.cadence);
        climate_=regional_weather::Cache{s.world.seed};
        ready_=true;return true;
    }
    // Trusted storage adapter only. External lineage must be validated
    // before admitting an alternate history view; ordinary restore is strict.
    template<class Validate>
    bool restore_with_population(const State& s,const Observation& o,const Validate& validate) {
        if(attempted_)return false;
        attempted_=true;
        if(!world_step::compatible_persistable_laws(s.laws,s.cadence)||
           !valid_with_population(s,validate))return false;
        state_=s;observation_=o;
        state_.laws=world_step::persistable_laws(state_.cadence);
        climate_=regional_weather::Cache{s.world.seed};
        external_history_=true;ready_=true;return true;
    }
    bool ready() const noexcept {return ready_;}
    const State& state() const noexcept {return state_;}
    const Observation& observation() const noexcept {return observation_;}
    // Bind cadence on the first successful step; restored worlds cannot
    // silently change rules at the next call.
    // No repeated generation, observer input or duplicate ecology tick.
    bool step(std::uint64_t cadence) noexcept {
        return world_step::step(*this,cadence);
    }
    template<class Validate>
    bool step_with_population(std::uint64_t cadence,const Validate& validate) noexcept {
        return external_history_&&world_step::step(*this,cadence,validate);
    }
private:
    template<class Validate>
    friend bool world_step::step(Simulation& sim,std::uint64_t cadence,const Validate& validate) noexcept;
    friend bool world_step::step(Simulation& sim,std::uint64_t cadence) noexcept;
};
}
namespace genesis::world_step {
inline bool step(integrated::Simulation& sim,std::uint64_t cadence) noexcept {
    if(sim.external_history_) return false;
    return step(sim,cadence,valid_population);
}
template<class Validate>
inline bool step(integrated::Simulation& sim,std::uint64_t cadence,const Validate& validate) noexcept {
    if(!sim.ready_||!cadence) return false;
    auto& s=sim.state_;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Reset the receipt prefix only. No population-sized clear per tick.
    sim.observation_.disaster.size=0;sim.observation_.disaster.tick=0;
    sim.observation_.environment.size=0;sim.observation_.environment.tick=0;
#endif
    if(!compatible_persistable_laws(s.laws,s.cadence)) return false;
    if(s.cadence&&s.cadence!=cadence) return false;
#ifdef PG_GARDEN_SANCTUARY_PROBE
    if(!garden::valid_before_tick(s.world,s.garden)){sim.ready_=false;return false;}
#endif
    s.cadence=cadence;
    s.laws=persistable_laws(cadence);
    const shelter::ServiceSlots* shelter_budget=nullptr;
#ifdef PG_SHELTER_CONDITION_PROBE
        if(s.world.tick==std::numeric_limits<std::uint64_t>::max()||
           !infrastructure::sync_shelters(s.shelter_conditions,s.sites,s.world.tick+1)){
            sim.ready_=false;return false;
        }
        const auto slots=infrastructure::shelter_slots(s.shelter_conditions,s.world.tick+1);
        shelter_budget=&slots;
#endif
        terrain_renewal::Policy policy{s.terrain,{s.sites},s.wild,&sim.climate_
#ifdef PG_ROOTED_FORAGE_PROBE
            ,&s.wild
#endif
#ifdef PG_DIFFUSE_LAND_WATER_PROBE
            ,&s.drainage
#endif
        };
#ifdef PG_GARDEN_SANCTUARY_PROBE
        policy.sanctuary=&s.garden.sanctuary;
#endif
#ifdef PG_LAB_THERMAL_EXPERIMENT
#ifdef PG_HOUSING_OCCUPANCY_PROBE
        const auto thermal_shelters=thermal::capture_shelters(s.world,s.sites,
            s.shelter_conditions,s.residences);
        const thermal::Context thermal_context{s.terrain,sim.climate_,
            s.garden.sanctuary,thermal_shelters.view()};
#else
        const thermal::Context thermal_context{s.terrain,sim.climate_,s.garden.sanctuary};
#endif
        const thermal::Scope thermal_scope{s.world,thermal_context};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Resolve the annual proposal only on a due tick or year change.
        // The same seeded calendar remains authoritative in exceptional::advance.
        event_spectrum::Proposal disaster_proposal{};
        if(s.world.tick==UINT64_MAX){sim.ready_=false;return false;}
        const auto due=s.world.tick+1;
        const auto year=annual_world::year_at(due);
        if(s.falls.scheduled.year!=year||s.falls.scheduled.tick==due){
            const auto p=event_spectrum::schedule(s.world.seed,year);
            if(p.tick==due&&spectrum_disaster::admitted(p))disaster_proposal=p;
        }
#endif
        if(!livestock::step_with_renewal(s.world,s.knowledge,s.sites,s.reserve,s.cooked,
             s.sheltered,s.home,s.farms,s.water,s.wild,s.ecology,s.animals,
             sim.observation_.production,sim.observation_.discovery_event,sim.observation_.construction_event,
             cadence,policy,&s.fish,true,&s.drainage,shelter_budget,validate
#ifdef PG_BUILDING_UPKEEP_PROBE
             ,&s.shelter_conditions,&s.upkeep
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
             ,&s.residences
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
             ,ExistingOldAge{},&s.garden.sanctuary
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
             ,&s.wounds
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
             ,disaster_proposal.year?&disaster_proposal:nullptr,&sim.observation_.disaster,&s.military_equipment,&s.minerals
#endif
             )) {
            sim.ready_=false;
            return false;
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Late strategic events follow local conflict and delivery, but
        // precede the shared garden, jobs, recovery and custody finalizers.
        if(s.world.tick&&s.world.tick%ticks_per_year==0){
            // Earlier hazards may have killed a service member this tick.
            // Return the actual issued equipment before force aggregation.
            if(!military::equipment::reconcile_deaths(s.military_equipment,s.world)){
                sim.ready_=false;return false;
            }
            const auto war=military::war::runtime::finish(s.world,s.knowledge,s.sites,
                s.farms,s.residences,s.military_equipment,s.wild.raw_hides,s.wounds,&s.garden.sanctuary);
            if(war==military::war::Status::failed){sim.ready_=false;return false;}
            if(war==military::war::Status::applied){
                discovery::reconcile_holders(s.world,s.knowledge);
                discovery::mirror_experiment(s.knowledge);
            }
        }
#endif
        phase_profile::mark(phase_profile::Phase::finalization);
#ifdef PG_EXCEPTIONAL_FALL_PROBE
        if(!exceptional::advance(s.world,s.falls,sim.observation_.fall
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                ,&s.garden.sanctuary
#endif
                )){
            sim.ready_=false;return false;
        }
#endif
        #ifdef PG_SHELTER_CONDITION_PROBE
        if(!infrastructure::sync_shelters(s.shelter_conditions,s.sites,s.world.tick)){
            sim.ready_=false;return false;
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(sim.observation_.fall.kind==exceptional::Kind::spectrum_stock_impact&&
           !spectrum_environment::apply(s.world,s.sites,s.shelter_conditions,s.wild,
               sim.observation_.fall,sim.observation_.environment)){
            sim.ready_=false;return false;
        }
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
        infrastructure::reconcile_roles(s.world,s.knowledge,s.sites,s.shelter_conditions,s.upkeep.roles);
#ifdef PG_HOUSING_OCCUPANCY_PROBE
        housing::reconcile(s.world,s.sites,s.shelter_conditions,s.residences);
#endif
#endif
        #endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    if(!garden::complete_integrated_tick(s.world,s.garden,validate)){
        sim.ready_=false;return false;
    }
#endif
 #ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    for(unsigned i=1;i<construction::store_count;++i)
        if(!workplace_responsibility::reconcile(s.world,s.knowledge,s.sites,multi_field::store_position(s.farms,i),
              construction::store_slot(i),career::registry::Role::storekeeper)){
            sim.ready_=false;return false;
        }
    for(unsigned i=1;i<construction::enclosure_count;++i)
        if(!workplace_responsibility::reconcile(s.world,s.knowledge,s.sites,multi_field::herder_position(s.farms,i),
              construction::enclosure_slot(i),career::registry::Role::livestock_handler)){
            sim.ready_=false;return false;
        }
    if(!farm_responsibility::reconcile(s.world,s.knowledge,s.sites,s.farms.roles)||
       !workplace_responsibility::reconcile(s.world,s.knowledge,s.sites,s.farms.storekeeper,
           construction::store,career::registry::Role::storekeeper)||
       !workplace_responsibility::reconcile(s.world,s.knowledge,s.sites,s.farms.herder,
           construction::enclosure,career::registry::Role::livestock_handler)||
       !workplace_review::finish(s.world,s.knowledge,s.sites,s.farms
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,&s.reserve
#endif
            )){
        sim.ready_=false;return false;
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Succession may have changed a storekeeper during the annual review.
    if(!career_support::observe(s.world,s.knowledge,s.sites,s.farms,s.reserve)||
       !career_support::reconcile(s.world,s.knowledge,s.sites,s.farms,s.reserve)||
       !career_support::review_independent(s.world,s.knowledge,s.sites,s.farms,s.reserve,
#ifdef PG_BUILDING_UPKEEP_PROBE
            &s.upkeep.roles,
#else
            nullptr,
#endif
            &s.garden.sanctuary)){
        sim.ready_=false;return false;
    }
#endif
#endif
 #ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    if(!injury::runtime::finish(s.wounds,s.world)){sim.ready_=false;return false;}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // No resurrected or phantom equipment after mortality/archive compaction.
    // Zero active checkouts avoid a full tile scan on ordinary world ticks.
    if(!material_tools::reconcile_custodians(s.wild.raw_hides.tools,s.world)){
        sim.ready_=false;return false;
    }
    if(!construction::reconcile_builders(s.world,s.sites)||
       !manure::reconcile_carrier(s.world,s.animals.organic)||
       !military::equipment::reconcile_deaths(s.military_equipment,s.world)||
       !food_council::reconcile(s.world,s.knowledge,s.sites,s.farms,&s.garden.sanctuary)){
        sim.ready_=false;return false;
    }
#endif
    return true;
}
}
