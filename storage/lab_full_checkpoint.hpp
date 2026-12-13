#pragma once
#include "../core/integrated_world.hpp"
#include "lab_world_component.hpp"
#include "lab_economy_component.hpp"
#include "lab_ecology_component.hpp"
#include "lab_infrastructure_component.hpp"
#include "lab_research_state_component.hpp"
#include "lab_garden_component.hpp"
#include "annual_event_component.hpp"
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
#include "injury_registry_component.hpp"
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#include "../core/personality_development.hpp"
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "../core/personality_parenthood.hpp"
#endif
#endif
#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>

namespace genesis::storage::lab_full_checkpoint {
inline constexpr std::uint32_t magic=0x464c4750; // PGLF
inline constexpr std::uint16_t version=2;
#ifdef PG_FOOD_MOISTURE_PROBE
// Same layout, different law. A control save must never silently resume
// under a new consumption policy, even with an otherwise valid CRC.
inline constexpr std::uint16_t rules=2;
#else
inline constexpr std::uint16_t rules=1;
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
inline constexpr std::uint8_t component_count=8;
#else
inline constexpr std::uint8_t component_count=7;
#endif
// Both composite formats use the same component order. Derive the
// maximum wire allocation from their authoritative codec contracts, not
// a fixed megabyte estimate or the size of an early-life save.
inline constexpr std::array<std::size_t,component_count> component_limits{
    lab_biology::limit,lab_economy::limit,lab_ecology::size,
    lab_infrastructure::size,lab_research_state::limit,
    annual_event_component::size,lab_garden::limit
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    ,injury_registry::max_bytes
#endif
};
inline constexpr std::size_t normal_envelope_bytes=49+4*component_count+4;
inline constexpr std::size_t archive_envelope_bytes=normal_envelope_bytes+40+8*death_cause_count;
inline constexpr bool component_budget_valid() noexcept {
    std::size_t total=archive_envelope_bytes;
    for(const auto n:component_limits){
        if(!n||n>UINT32_MAX||n>std::numeric_limits<std::size_t>::max()-total)return false;
        total+=n;
    }
    return true;
}
static_assert(component_budget_valid(),"full checkpoint exceeds representable wire size");
inline constexpr std::size_t payload_limit=[]() constexpr {
    std::size_t total=0;
    for(const auto n:component_limits)total+=n;
    return total;
}();
inline constexpr std::size_t normal_limit=normal_envelope_bytes+payload_limit;
// The shared host-file budget must accommodate the larger archive header.
// External lifetime history is indexed separately and never enters this sum.
inline constexpr std::size_t limit=archive_envelope_bytes+payload_limit;
inline void require_component_length(std::size_t index,std::size_t length) {
    if(index>=component_limits.size()||!length||length>component_limits[index])
        throw std::runtime_error("full checkpoint component outside wire budget");
}
struct Context {std::uint64_t seed{},tick{},cadence{};};
struct Snapshot {
    Context context{};
    std::unique_ptr<integrated::State> state;
};
inline constexpr std::uint64_t mix(std::uint64_t h,std::uint64_t v) noexcept {
    return (h^v)*UINT64_C(1099511628211);
}
inline constexpr std::uint64_t profile_identity() noexcept {
    std::uint64_t h=UINT64_C(14695981039346656037);
    h=mix(h,world_step::persistable_rules_id);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    h=mix(h,manure::cargo_lifecycle_version);
    h=mix(h,manure::paid::version);
    h=mix(h,pollution_exposure::version);h=mix(h,pollution::evidence_version);
    h=mix(h,water_finder::version);h=mix(h,waste_handler::version);
    h=mix(h,pollution::disposal_capacity);
    h=mix(h,local_supply::version);h=mix(h,forager::version);h=mix(h,food_work::portable_delivery_version);
    h=mix(h,carrying::version);h=mix(h,migration_routes::version);h=mix(h,seasonal_observation::version);h=mix(h,cooperative_hunting::version);h=mix(h,animal_tracking::version);h=mix(h,food_work::animal_tracking_version);h=mix(h,tracking_base_ticks);
    h=mix(h,disease_episode_version);h=mix(h,disease_magnitude::domain);
    // Scheduling policy affects deterministic continuation even when the
    // saved wire layout is unchanged. Bind it to standalone checkpoints,
    // not only the run-directory metadata.
    h=mix(h,hides::runtime::version);h=mix(h,material_handoff::version);
    h=mix(h,cordage::version);
    h=mix(h,clothing::version);h=mix(h,clothing::cold_relief);h=mix(h,ticks_per_year);
    h=mix(h,career::work_time::version);h=mix(h,workplace_review::version);
    for(auto role:career::work_time::roles)h=mix(h,role);
    h=mix(h,military::inclination_version);
    h=mix(h,military::service::version);
    h=mix(h,military::guard::version);h=mix(h,military::practice::version);
    h=mix(h,military::command::version);h=mix(h,military::readiness::version);
    h=mix(h,military::war::runtime::version);h=mix(h,military::war::version);
    h=mix(h,military::war::war_bit);h=mix(h,military::war::casualty_domain);
    h=mix(h,military::war::desertion_domain);h=mix(h,military::war::condition_cost);
    h=mix(h,military::escalation::version);h=mix(h,military::contest::version);
    h=mix(h,military::command::band_minimum);h=mix(h,military::command::review_interval);
    h=mix(h,military::guard::warrior_actions);h=mix(h,military::guard::veteran_actions);
    h=mix(h,batches::unified_preservation_version);
    h=mix(h,cooking::effect_version);
    h=mix(h,spectrum_disaster::personality_version);
    h=mix(h,spectrum_disaster::survivor_significance);
    h=mix(h,military::service::grade_count);
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    h=mix(h,injury_registry::magic);h=mix(h,injury_registry::version);
    h=mix(h,injury_component::version);h=mix(h,injury::runtime::version);
    h=mix(h,injury::recovery_domain);h=mix(h,injury::runtime::rule);
    for(const auto& row:injury::runtime::natural_row){h=mix(h,row.duration_ticks);h=mix(h,row.winning_faces);}
    for(const auto& row:injury::runtime::first_aid_row){h=mix(h,row.duration_ticks);h=mix(h,row.winning_faces);}
    h=mix(h,injury::runtime::first_aid_rule);h=mix(h,injury::runtime::treatment_wood);
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    for(const auto value:local_conflict::runtime::identity_parameters)h=mix(h,value);
    h=mix(h,local_conflict::observation::version);
#endif
#ifdef PG_LAB_WORK_ACCIDENT_EXPERIMENT
    h=mix(h,work_accident::domain);h=mix(h,work_accident::version);
    h=mix(h,work_accident::faces);h=mix(h,work_accident::winning_faces);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    h=mix(h,multi_field::scheduling_version);h=mix(h,project_labor::version);
#endif
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
    h=mix(h,work_accident::event_namespace);
#endif
#endif
#ifdef PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
    h=mix(h,hazards::runtime::domain);h=mix(h,hazards::runtime::version);
    h=mix(h,hazards::runtime::interval);h=mix(h,hazards::runtime::attack_bp);
    h=mix(h,hazards::runtime::escape_base_bp);h=mix(h,hazards::runtime::escape_per_affinity_bp);
#endif
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
    h=mix(h,UINT64_C(0x4544454e52455331));
    h=mix(h,sanctuary_resource_rules_version);
#endif
#ifdef PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT
    h=mix(h,UINT64_C(0x4449534541534531));
    h=mix(h,disease_introduction::version);
    h=mix(h,disease_introduction::winning_faces);
    h=mix(h,disease_introduction::interval);
    h=mix(h,disease_introduction::faces);
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    h=mix(h,water_treatment::version);h=mix(h,water_treatment::environmental_strain);
    h=mix(h,water_treatment::fuel_cost);
    for(unsigned level=0;level<=5;++level)h=mix(h,probability::operating_level(level).benefit);
#endif
#endif
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
    h=mix(h,annual_policy::version);
    h=mix(h,event_spectrum::title_catalog_version);
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    // Parameter changes define a new experiment, not a compatible resume.
    for(const auto value:family_rules::identity_parameters)h=mix(h,value);
#endif
    h=mix(h,freshwater::rules_version);
#ifdef PG_GARDEN_SANCTUARY_PROBE
    h=mix(h,calendar::simulation_rules_version);
#endif
#ifdef PG_LAB_THERMAL_EXPERIMENT
    h=mix(h,thermal::rules_version);
#endif
#ifdef PG_LAB_HARVEST_EVIDENCE
    // Keep immutable evidence profiles distinct even though animal rules are unchanged.
    h=mix(h,harvest::evidence_version);
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    h=mix(h,personality_development::version);
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
    h=mix(h,personality_development::parenthood::version);
#endif
    h=mix(h,lab_biology::citizen_bytes);
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    h=mix(h,genesis_initial_age);h=mix(h,genesis_cohort_size);
    h=mix(h,lab_biology::citizen_bytes);
#endif
    h=mix(h,lab_biology::magic);h=mix(h,lab_biology::version);h=mix(h,lab_biology::rules);
    h=mix(h,lab_economy::magic);h=mix(h,lab_economy::version);h=mix(h,lab_economy::rules);
    h=mix(h,lab_economy::rule_identity());
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    h=mix(h,UINT64_C(0x4d415444454d414e));
    h=mix(h,material_demand::version);
    h=mix(h,UINT64_C(0x5345525644454d41));
    h=mix(h,injury::medical::service_demand_version);
    h=mix(h,UINT64_C(0x52455344454d414e));
    h=mix(h,discovery::demand_version);
    h=mix(h,discovery::teaching_work_version);
    h=mix(h,manure::demand_version);
#endif
    h=mix(h,lab_ecology::magic);h=mix(h,lab_ecology::version);h=mix(h,lab_ecology::rules);
    h=mix(h,lab_infrastructure::magic);h=mix(h,lab_infrastructure::version);
    h=mix(h,lab_infrastructure::rules);
    h=mix(h,lab_research_state::magic);h=mix(h,lab_research_state::version);
    h=mix(h,lab_research_state::rules);h=mix(h,lab_research_state::rule_identity());
    h=mix(h,annual_event_component::magic);h=mix(h,annual_event_component::version);h=mix(h,annual_event_component::rules);
    h=mix(h,lab_garden::magic);h=mix(h,lab_garden::version);h=mix(h,lab_garden::rules);
#ifdef PG_FOOD_MOISTURE_PROBE
    h=mix(h,hydration::food_moisture_rules_version);
    h=mix(h,hydration::moisture_points(hydration::MealSource::freshly_caught_fish));
#endif
    h=mix(h,width);h=mix(h,height);h=mix(h,descendant_capacity);h=mix(h,history_capacity);
#ifdef PG_LAB_STORAGE_PRESERVATION_EXPERIMENT
    h=mix(h,UINT64_C(0x53544f524147454c));
    h=mix(h,batches::storage_preservation_version);
#endif
    return h;
}
inline bool valid(const Snapshot& snapshot) noexcept {
    if(!snapshot.state)return false;
    const auto& s=*snapshot.state;
    return snapshot.context.seed==s.world.seed&&snapshot.context.tick==s.world.tick&&
        snapshot.context.cadence==s.cadence&&integrated::valid(s)&&
        world_step::compatible_persistable_laws(s.laws,s.cadence);
}
inline void append(Writer& out,const Bytes& part) {
    if(part.size()>std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("full checkpoint component exceeds wire length");
    out.field(static_cast<std::uint32_t>(part.size()));
}
// Both envelope encoders must reject impossible sizes before concatenating
// component buffers. Include the already-written header and outer CRC.
inline std::size_t checked_envelope_size(std::size_t header,std::size_t payload) {
    if(header>limit-4||payload>limit-header-4)
        throw std::runtime_error("full checkpoint exceeds size limit");
    return header+payload+4;
}
inline std::size_t add_payload(std::size_t total,std::size_t part) {
    if(total>limit||part>limit-total)
        throw std::runtime_error("full checkpoint payload too large");
    return total+part;
}
inline Bytes take(Reader& in,std::uint32_t length) {
    if(in.pos>in.limit||length>in.limit-in.pos)
        throw std::runtime_error("truncated full checkpoint component");
    const auto first=in.bytes.begin()+static_cast<std::ptrdiff_t>(in.pos);
    in.pos+=length;
    return Bytes(first,first+static_cast<std::ptrdiff_t>(length));
}
inline Bytes encode(const integrated::State& s) {
    if(!integrated::valid(s)||!world_step::compatible_persistable_laws(s.laws,s.cadence))
        throw std::runtime_error("invalid full-engine state");
    const auto seed=s.world.seed,tick=s.world.tick,cadence=s.cadence;
    const auto world=lab_biology::encode(s.world);
    const auto economy=lab_economy::encode(s);
    const auto ecology=lab_ecology::encode(s,{seed,tick,livestock::captures(s.animals),livestock::meat_produced(s.animals)});
    const auto infrastructure=lab_infrastructure::encode(s);
    const auto research=lab_research_state::encode(s);
    const auto events=annual_event_component::encode(s.falls,seed,tick);
    const auto garden=lab_garden::encode(s.world,s.garden);
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    const auto wounds=injury_registry::encode(s.wounds,s.world);
#endif
    const std::array<const Bytes*,component_count> parts={
        &world,&economy,&ecology,&infrastructure,&research,&events,&garden
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        ,&wounds
#endif
    };
    Writer out;
    out.bytes.reserve(512*1024);
    out.field(magic);out.field(version);out.field(rules);
    out.field(static_cast<std::uint16_t>(width));out.field(static_cast<std::uint16_t>(height));
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));out.field(component_count);
    out.field(seed);out.field(tick);out.field(cadence);out.field(profile_identity());
    std::size_t payload_size=0;
    for(std::size_t i=0;i<parts.size();++i) {
        require_component_length(i,parts[i]->size());
        payload_size=add_payload(payload_size,parts[i]->size());
        append(out,*parts[i]);
    }
    out.bytes.reserve(checked_envelope_size(out.bytes.size(),payload_size));
    for(const auto* part:parts)out.bytes.insert(out.bytes.end(),part->begin(),part->end());
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>limit)throw std::runtime_error("full checkpoint exceeds size limit");
    return std::move(out.bytes);
}
inline Bytes encode(const integrated::Simulation& sim){return encode(sim.state());}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes) {
    if(bytes.size()<normal_envelope_bytes||bytes.size()>normal_limit)
        throw std::runtime_error("invalid full checkpoint size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full checkpoint CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},history{};
    std::uint8_t count{};Context context{};std::uint64_t identity{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(history);in.field(count);
    in.field(context.seed);in.field(context.tick);in.field(context.cadence);in.field(identity);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       active!=descendant_capacity||history!=history_capacity||count!=component_count||
       identity!=profile_identity())throw std::runtime_error("unsupported full checkpoint profile");
    std::array<std::uint32_t,component_count> lengths{};
    std::size_t total=0;
    for(std::size_t i=0;i<lengths.size();++i){
        in.field(lengths[i]);
        require_component_length(i,lengths[i]);
        total=add_payload(total,lengths[i]);
    }
    if(total!=end-in.pos)throw std::runtime_error("full checkpoint component lengths mismatch");
    std::array<Bytes,component_count> parts;
    for(std::size_t i=0;i<parts.size();++i)parts[i]=take(in,lengths[i]);
    if(in.pos!=end)throw std::runtime_error("trailing full checkpoint data");
    auto world=lab_biology::decode(parts[0],context.seed,context.tick);
    auto economy=lab_economy::decode(parts[1],*world);
    if(economy->cadence!=context.cadence)throw std::runtime_error("full checkpoint cadence mismatch");
    auto research=lab_research_state::decode(parts[4],*world,context.cadence);
    auto garden=lab_garden::decode(parts[6],*world);
    const lab_ecology::Context ecology_context{
        context.seed,context.tick,livestock::captures(economy->animals),livestock::meat_produced(economy->animals)};
    auto ecology=lab_ecology::decode(parts[2],ecology_context);
    auto infrastructure=lab_infrastructure::decode(parts[3],*world,research->knowledge);
    auto state=std::make_unique<integrated::State>();
    state->world=*world;
    lab_economy::install(*state,*economy);
    lab_research_state::install(*state,*research);
    lab_ecology::install(*state,*ecology);
    lab_infrastructure::install(*state,*infrastructure);
    lab_garden::install(*state,*garden);
    annual_event_component::decode(parts[5],context.seed,context.tick,state->falls);
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    state->wounds=injury_registry::decode(parts[7],state->world);
#endif
    auto result=std::make_unique<Snapshot>();
    result->context=context;result->state=std::move(state);
    if(!valid(*result))throw std::runtime_error("full checkpoint failed integrated validation");
    return result;
}
inline bool install(integrated::Simulation& sim,const Snapshot& snapshot) noexcept {
    if(!valid(snapshot))return false;
    integrated::Observation observation{};
    return sim.restore(*snapshot.state,observation);
}
}
