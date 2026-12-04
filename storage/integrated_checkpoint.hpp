#pragma once
#ifdef PG_FOOD_MOISTURE_PROBE
#error "Food moisture requires its separately identified full-lab checkpoint profile"
#endif
#ifdef PG_D1000_RESEARCH_PROBE
#error "Native d1000 research requires separately qualified persistent rules identity"
#endif
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
#error "Advanced geology requires versioned mineral IDs, admission reports and migration"
#endif
// Reject experimental ecology state/rules before serialization can
// silently omit fields or restore a world under incompatible rules.
#if defined(PG_WILDLIFE_ENCOUNTER_PROBE) || defined(PG_ROOTED_FORAGE_PROBE) || defined(PG_WILDLIFE_CONDITION_PROBE) || defined(PG_WILDLIFE_AGE_PROBE) || defined(PG_WILDLIFE_ACCESS_PROBE) || defined(PG_LAND_WATER_BUDGET_PROBE) || defined(PG_WILDLIFE_CAUSE_EVIDENCE) || defined(PG_WILDLIFE_ESCAPE_PROBE)
#error "Experimental ecology requires explicit versioned checkpoint fields and replay qualification"
#endif
#ifdef PG_SKILLS_PROBE
#error "Skills require versioned active and archive codec, migration and qualification"
#endif
#ifdef PG_RPG_AGING_PROBE
#error "Aging rules require qualified persistent replay and inventory semantics"
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
#error "Parental development requires versioned citizen and archive persistence"
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
#error "Inherited intelligence requires versioned citizen and archive persistence"
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
#error "Inherited strength requires qualified persistent inventory and citizen rules"
#endif
#if defined(PG_DEPRIVATION_CLOCK_PROBE) || defined(PG_INHERITED_CONSTITUTION_PROBE)
#error "Deprivation and constitution require versioned persistence and qualification"
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
#error "Inherited perception requires qualified persistent citizen and archive rules"
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
#error "Inherited endurance requires versioned citizen and archive persistence"
#endif
#ifdef PG_FAMILY_PROVISIONING_PROBE
#error "Family provisioning requires qualified persistent rules"
#endif
#ifdef PG_DAILY_SUBSISTENCE_PROBE
#error "Daily subsistence requires qualified physical stock and deprivation rules"
#endif
#ifdef PG_SETTLED_FOUNDER_PROBE
#error "Settled founder experiment requires separately qualified persistent rules"
#endif
#if defined(PG_PORTABLE_SUPPLIES_PROBE) || defined(PG_PORTABLE_USE_FIRST_PROBE) || defined(PG_RESERVE_GOAL_PROBE) || defined(PG_SURVIVAL_PRIORITY_PROBE)
#error "Portable supplies require a versioned citizen, world and archive schema"
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
#error "Resource memory requires a versioned persistent citizen and history schema"
#endif
#if defined(PG_AGE_NUTRITION_PROBE) || defined(PG_SCARCITY_EXPLORATION_PROBE) || defined(PG_CARE_TRIAGE_PROBE)
#error "Experimental survival policies require a separately qualified persistent rules version"
#endif
#ifdef PG_EXCEPTIONAL_FALL_PROBE
#error "Exceptional falls require versioned checkpoint and material archive support"
#endif
#if defined(PG_FOOD_BATCH_PROBE) || defined(PG_FOOD_DRYING_PROBE) || defined(PG_STORE_USE_PROBE)
#error "Age-aware food stores and drying require versioned persistence"
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
#error "Farm recovery accounting requires versioned persistence"
#endif
#ifdef PG_ANNUAL_SENESCENCE_PROBE
#error "Annual senescence requires qualified persistent rules version"
#endif
#ifdef PG_MORTAL_FARMING_PROBE
#error "Mortal farming requires a qualified persistent rules and schema version"
#endif
#ifdef PG_MORTAL_APTITUDE_PROBE
#error "Mortal aptitude experiment has no admitted persistent checkpoint rules version"
#endif
#include "../core/integrated_world.hpp"
#include "integrated_ecology_fields.hpp"
#include <memory>
#include <string>
#include <utility>
namespace genesis::storage::integrated_checkpoint {
inline constexpr std::uint32_t magic=0x49434750; // PGCI, distinct from legacy PGCP
#ifdef PG_PHYSICAL_SURFACE_PROBE
inline constexpr std::uint16_t surface_version_bump=2;
#else
inline constexpr std::uint16_t surface_version_bump=0;
#endif
#if defined(PG_HOUSING_OCCUPANCY_PROBE) && defined(PG_STONE_TOOL_BENEFIT_PROBE)
inline constexpr std::uint16_t version=8+surface_version_bump;
#elif defined(PG_BUILDING_UPKEEP_PROBE) && defined(PG_STONE_TOOL_BENEFIT_PROBE)
#error "Use the explicitly versioned combined housing profile"
#elif defined(PG_HOUSING_OCCUPANCY_PROBE)
inline constexpr std::uint16_t version=7+surface_version_bump;
#elif defined(PG_BUILDING_UPKEEP_PROBE)
inline constexpr std::uint16_t version=6+surface_version_bump;
#elif defined(PG_STONE_TOOL_BENEFIT_PROBE) && defined(PG_SHELTER_CONDITION_PROBE)
#error "Combined experimental checkpoint layout is not qualified"
#elif defined(PG_STONE_TOOL_BENEFIT_PROBE)
inline constexpr std::uint16_t version=3+surface_version_bump;
#elif defined(PG_SHELTER_CONDITION_PROBE)
inline constexpr std::uint16_t version=2+surface_version_bump;
#else
inline constexpr std::uint16_t version=1+surface_version_bump;
#endif
// Explicit test-world rules upgrades; no reinterpretation of in-flight pregnancies.
#ifdef PG_PHYSICAL_SURFACE_PROBE
// Physical maps use the new deterministic land-only pathfinder. Reserve
// rule IDs 1/2 for pre-pathfinder profiles so old saves fail closed.
// Physical rules include surface identity, land-only movement, marine fish,
 // saltwater separation and shoreline freshwater drinking.
inline constexpr std::uint16_t physical_rules_offset=5;
#else
inline constexpr std::uint16_t physical_rules_offset=0;
#endif
#if defined(PG_REALISTIC_GESTATION_PROBE) && !(defined(PG_HOUSING_OCCUPANCY_PROBE) && defined(PG_STONE_TOOL_BENEFIT_PROBE) && defined(PG_INFANT_CARE_PROBE))
#error "Gestation calibration requires the combined civilization beta"
#endif
#if defined(PG_REALISTIC_GESTATION_PROBE)
inline constexpr std::uint16_t rules=15+physical_rules_offset;
#elif defined(PG_HOUSING_OCCUPANCY_PROBE) && defined(PG_STONE_TOOL_BENEFIT_PROBE) && defined(PG_INFANT_CARE_PROBE)
inline constexpr std::uint16_t rules=14+physical_rules_offset;
#elif defined(PG_HOUSING_OCCUPANCY_PROBE) && defined(PG_STONE_TOOL_BENEFIT_PROBE)
inline constexpr std::uint16_t rules=13+physical_rules_offset;
#elif defined(PG_HOUSING_OCCUPANCY_PROBE) && defined(PG_INFANT_CARE_PROBE)
inline constexpr std::uint16_t rules=12+physical_rules_offset;
#elif defined(PG_HOUSING_OCCUPANCY_PROBE)
inline constexpr std::uint16_t rules=11+physical_rules_offset;
#elif defined(PG_BUILDING_UPKEEP_PROBE) && defined(PG_INFANT_CARE_PROBE)
inline constexpr std::uint16_t rules=10+physical_rules_offset;
#elif defined(PG_BUILDING_UPKEEP_PROBE)
inline constexpr std::uint16_t rules=9+physical_rules_offset;
#elif defined(PG_STONE_TOOL_BENEFIT_PROBE) && defined(PG_INFANT_CARE_PROBE)
inline constexpr std::uint16_t rules=4+physical_rules_offset;
#elif defined(PG_STONE_TOOL_BENEFIT_PROBE)
inline constexpr std::uint16_t rules=3+physical_rules_offset;
#elif defined(PG_INFANT_CARE_PROBE)
inline constexpr std::uint16_t rules=2+physical_rules_offset;
#else
inline constexpr std::uint16_t rules=1+physical_rules_offset;
#endif
inline constexpr bool supported_rules(std::uint16_t r) noexcept {
    return r==rules||(rules==2&&r==1);
}
inline constexpr std::size_t limit=512*1024;
static_assert(sizeof(unsigned)==4,"checkpoint unsigned fields require 32-bit width");
template<class IO,class S,class O> void fields(IO& io,S& s,O& o) {
    world_fields<true>(io,s.world);
    integrated_ecology_fields(io,s);
    integrated_economy_fields(io,s);
#ifdef PG_SHELTER_CONDITION_PROBE
    for(auto& c:s.shelter_conditions){
        io.field(c.remaining);io.field(c.completion);io.field(c.last_wear);io.field(c.last_repair);
        io.field(c.wear);io.field(c.restored);io.field(c.wood);io.field(c.stone);
    }
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    for(auto& worker:s.upkeep.last_worker)io.field(worker);
    for(auto& role:s.upkeep.roles){
        io.field(role.manager);io.field(role.since);io.field(role.last_near);
        io.field(role.assignments);io.field(role.vacancies);
    }
#endif
#ifdef PG_HOUSING_OCCUPANCY_PROBE
    for(auto& hut:s.residences.beds)for(auto& bed:hut){io.field(bed.id);io.field(bed.since);io.field(bed.last_near);}
    io.field(s.residences.admitted);io.field(s.residences.departed);
#endif
    io.field(s.cadence);
    auto& f=s.founding;
    io.field(f.requested_seed);io.field(f.accepted_seed);io.field(f.attempts);
    flag(io,f.accepted);
    auto& r=f.report;
    for(auto& n:r.biomes) io.field(n);
    for(auto& n:r.ore) io.field(n);
    for(auto& n:r.groups) io.field(n);
    for(auto& n:r.water_regions) io.field(n);
    for(auto& n:r.fish_regions) io.field(n);
    io.field(r.fish_tiles);io.field(r.founder_pairs);io.field(r.wet_sinks);
    tile_index(io,r.spawn_a);tile_index(io,r.spawn_b);
    flag(io,r.valid_data);flag(io,r.accepted);
    io.field(o.production.food);io.field(o.production.water);io.field(o.production.wood);
    io.field(o.discovery_event.kind);io.field(o.discovery_event.tech);io.field(o.discovery_event.founder);
    io.field(o.construction_event.kind);io.field(o.construction_event.type);io.field(o.construction_event.tile);io.field(o.construction_event.builder);
}
inline bool valid_observation(const integrated::Observation& o) noexcept {
    return unsigned(o.discovery_event.kind)<=unsigned(discovery::EventKind::abandoned)&&
           o.discovery_event.tech<discovery::tech_count&&o.discovery_event.founder<=2&&
           unsigned(o.construction_event.kind)<=unsigned(construction::EventKind::resumed)&&
           o.construction_event.type<construction::kind_count&&
           o.construction_event.tile<std::size_t(width)*height&&o.construction_event.builder<=2;
}
inline Bytes encode(const integrated::Simulation& sim,std::uint64_t generation) {
    if(!generation||!sim.ready()||!integrated::valid(sim.state())||
       !valid_observation(sim.observation())) throw std::runtime_error("invalid integrated checkpoint");
    Writer out;out.bytes.reserve(limit);
    out.field(magic);out.field(version);out.field(rules);out.field(generation);
    fields(out,sim.state(),sim.observation());
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>limit) throw std::runtime_error("integrated checkpoint too large");
    return std::move(out.bytes);
}
struct Decoded {
    std::unique_ptr<integrated::Simulation> simulation;
    std::uint64_t generation{};
    std::string error;
    std::uint16_t source_rules{};
};
inline Decoded decode(const Bytes& bytes) {
    try {
        if(bytes.size()<20||bytes.size()>limit) throw std::runtime_error("invalid integrated checkpoint size");
        const auto end=bytes.size()-4;
        Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
        if(checksum!=crc32(bytes,end)) throw std::runtime_error("integrated checkpoint CRC mismatch");
        Reader in{bytes,0,end};
        std::uint32_t m{};std::uint16_t v{},r{};std::uint64_t generation{};
        in.field(m);in.field(v);in.field(r);in.field(generation);
        if(m!=magic||v!=version||!supported_rules(r)||!generation)
            throw std::runtime_error("unsupported integrated checkpoint format, rules or generation");
        auto state=std::make_unique<integrated::State>();
        integrated::Observation observation{};
        fields(in,*state,observation);
        if(in.pos!=end||!valid_observation(observation)) throw std::runtime_error("invalid integrated payload");
        auto sim=std::make_unique<integrated::Simulation>();
        if(!sim->restore(*state,observation)) throw std::runtime_error("invalid integrated world state");
        return {std::move(sim),generation,{},r};
    }catch(const std::exception& e) {return {nullptr,0,e.what()};}
}
}
