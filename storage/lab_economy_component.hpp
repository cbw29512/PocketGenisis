#pragma once
#include "lab_economy_fields.hpp"
#include <memory>
#include <utility>

namespace genesis::storage::lab_economy {
inline constexpr std::uint32_t magic=0x454d4750; // PGME
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
inline constexpr std::uint16_t version=37,rules=2;
#elif defined(PG_LAB_FARM_POSITION_EXPERIMENT)
inline constexpr std::uint16_t version=5,rules=1;
#else
inline constexpr std::uint16_t version=2,rules=1;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Previous component allowance plus the maximum additional serialized
// actor ID and unit byte for each cargo slot. Outer envelope is unchanged.
inline constexpr std::size_t limit=64*1024+9*manure::cargo::slots+(32+60)*construction::store_count+
    military::equipment::wire_limit+military::strategic::wire_limit+military::deployment::wire_limit+military::consequences::wire_limit;
#else
inline constexpr std::size_t limit=64*1024;
#endif
inline constexpr std::uint64_t identity_mix(std::uint64_t h,std::uint64_t v) noexcept {
    return (h^v)*UINT64_C(1099511628211);
}
inline constexpr std::uint64_t rule_identity() noexcept {
    std::uint64_t h=UINT64_C(14695981039346656037);
    h=identity_mix(h,world_step::persistable_rules_id);
    h=identity_mix(h,agriculture::seed_cost);h=identity_mix(h,agriculture::harvest_yield);
    h=identity_mix(h,agriculture::stock_cap);h=identity_mix(h,agriculture::work_interval);
    h=identity_mix(h,static_cast<unsigned>(agriculture::tending_radius));
    h=identity_mix(h,soil::capacity);h=identity_mix(h,soil::plant_cost);
    h=identity_mix(h,soil::minimum_to_plant);h=identity_mix(h,soil::recovery_interval);
    h=identity_mix(h,irrigation::rate);h=identity_mix(h,irrigation::interval);
    h=identity_mix(h,livestock::capacity);h=identity_mix(h,livestock::breeding_floor);
    h=identity_mix(h,livestock::supply_target);h=identity_mix(h,livestock::supply_batch);
    h=identity_mix(h,livestock::supply_reserve);h=identity_mix(h,livestock::fodder_capacity);
    h=identity_mix(h,livestock::winter_feed_pulses);
    h=identity_mix(h,static_cast<unsigned>(livestock::species[0]));
    h=identity_mix(h,static_cast<unsigned>(livestock::species[1]));
    h=identity_mix(h,manure::capacity);h=identity_mix(h,manure::carry_capacity);
    h=identity_mix(h,manure::nutrient_value);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    h=identity_mix(h,pollution::version);h=identity_mix(h,manure::cargo::version);
    h=identity_mix(h,manure::cargo::slots);h=identity_mix(h,manure::cargo_lifecycle_version);
    h=identity_mix(h,food_council::version);h=identity_mix(h,polity::version);
    h=identity_mix(h,military::mandate::version);h=identity_mix(h,military::mandate::domain);
    h=identity_mix(h,military::equipment::version);h=identity_mix(h,military::equipment::capacity);
    h=identity_mix(h,production_trial::version);h=identity_mix(h,production_trial::domain);
    h=identity_mix(h,production_trial::loss_domain);h=identity_mix(h,military::production::version);
    h=identity_mix(h,military::strategic::version);h=identity_mix(h,military::strategic::domain);
    h=identity_mix(h,military::strategic::peace_domain);
    h=identity_mix(h,military::deployment::version);
    h=identity_mix(h,military::consequences::version);h=identity_mix(h,military::consequences::domain);
    h=identity_mix(h,injury::version_impairment);
    h=identity_mix(h,career_support::version);h=identity_mix(h,storage::goal::survey_interval);
    h=identity_mix(h,food_barter::version);
    h=identity_mix(h,food_barter::water_target);
    h=identity_mix(h,farm_distribution::logistics_version);
#endif
    h=identity_mix(h,world_admission::max_attempts);
    h=identity_mix(h,world_admission::min_biome_tiles);
    h=identity_mix(h,world_admission::min_mineral_units);
    h=identity_mix(h,world_admission::min_species_groups);
    h=identity_mix(h,world_admission::min_fish_tiles);
    h=identity_mix(h,terrain_surface::rules_id);
    h=identity_mix(h,terrain_surface::min_sea_level);
    h=identity_mix(h,terrain_surface::max_sea_level);
    h=identity_mix(h,terrain_surface::seed_domain);
    h=identity_mix(h,2); // founding region-grid dimension
    h=identity_mix(h,8); // minimum occupied tiles per founding region
    h=identity_mix(h,construction::field_count);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    h=identity_mix(h,construction::store_count);h=identity_mix(h,construction::enclosure_count);
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    h=identity_mix(h,farm_responsibility::version);
    h=identity_mix(h,farm_responsibility::local_radius);
    h=identity_mix(h,farm_responsibility::absence_grace);
    h=identity_mix(h,career::paid_rank_version);
    h=identity_mix(h,workplace_review::version);
    h=identity_mix(h,career::voluntary_baseline);
    h=identity_mix(h,ticks_per_year);
    for(auto years:{0u,5u,10u,20u})h=identity_mix(h,unsigned(career::rank(years*1000)));
#endif
    h=identity_mix(h,wildlife::species_count);
    h=identity_mix(h,static_cast<unsigned>(terrain_resources::Mineral::count));
    return h;
}
inline bool report_valid(const world_admission::Report& r) noexcept {
    constexpr auto tiles=std::size_t(width)*height;
    std::uint64_t biome_total=0,fish_total=0;
    for(auto n:r.biomes)biome_total+=n;
    for(auto n:r.fish_regions)fish_total+=n;
    if(biome_total!=tiles||r.fish_tiles>tiles||r.founder_pairs>tiles||
       r.wet_sinks>r.fish_tiles||fish_total!=r.fish_tiles||
       !r.founder_pairs||r.spawn_a>=tiles||r.spawn_b>=tiles||
       r.spawn_b!=r.spawn_a+1||r.spawn_a%width+1>=width) return false;
    for(auto n:r.groups)if(n>tiles)return false;
    for(auto n:r.water_regions)if(n>tiles)return false;
    return true;
}
template<class S> inline bool valid_fields(const World& w,const S& s,
                                            std::uint64_t cadence) noexcept {
    const auto& f=s.founding;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!military::strategic::valid(s.strategic_decisions,w.seed,w.tick,w.next_citizen_id)||
       !military::deployment::valid(s.deployments,s.strategic_decisions,w.seed,w.tick,w.next_citizen_id)||
       !military::consequences::valid(s.war_effects,s.deployments,w.seed)||
       !military::economy::reconciles_current(w,s.deployments,s.war_effects)||
       !military::political::valid(s.strategic_decisions,s.deployments,s.war_effects)||
       !s.war_effects.records.empty()||!s.deployments.records.empty()||s.strategic_decisions.decisions||
       !military::equipment::valid_custody(s.military_stock,w)||
       !military::equipment::replay_production(s.military_stock,w.seed)||
       s.military_stock.produced||s.military_stock.last_protective.tick)return false; // producer remains fail-closed
    for(unsigned i=0;i<construction::store_count;++i)
        if(!military::mandate::replay(food_council::at(s.farms,i).military,w.seed))return false;
#endif
    return s.cadence==cadence&&(!w.tick||cadence)&&
        world_step::compatible_persistable_laws(s.laws,cadence)&&
        multi_field::valid(s.farms)&&irrigation::valid(s.water)&&
        livestock::valid(s.animals)&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        manure::valid_carrier(w,s.animals.organic)&&food_council::valid_all(s.farms,w.tick)&&food_barter::valid(s.farms.market,w.tick)&&
#endif
        f.accepted&&f.report.valid_data&&
        f.report.accepted&&f.attempts>0&&f.attempts<=world_admission::max_attempts&&
        f.accepted_seed==w.seed&&report_valid(f.report);
}
inline bool valid(const integrated::State& s) noexcept {
    return valid_fields(s.world,s,s.cadence);
}
inline bool valid(const World& w,const Snapshot& s,std::uint64_t cadence) noexcept {
    return s.context.seed==w.seed&&s.context.tick==w.tick&&
           s.context.cadence==cadence&&valid_fields(w,s,cadence);
}
inline Bytes encode(const integrated::State& s) {
    if(!::genesis::storage::lab_economy::valid(s))throw std::runtime_error("invalid laboratory economy state");
    Writer out;
    out.bytes.reserve(2048);
    out.field(magic);out.field(version);out.field(rules);
    out.field(static_cast<std::uint16_t>(width));
    out.field(static_cast<std::uint16_t>(height));
    out.field(static_cast<std::uint16_t>(construction::field_count));
    out.field(static_cast<std::uint16_t>(wildlife::species_count));
    out.field(static_cast<std::uint16_t>(terrain_resources::Mineral::count));
    out.field(s.world.seed);out.field(s.world.tick);out.field(s.cadence);
    out.field(rule_identity());
    fields(out,s);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>limit)throw std::runtime_error("laboratory economy component too large");
    return std::move(out.bytes);
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& w) {
    if(bytes.size()<58||bytes.size()>limit)throw std::runtime_error("invalid laboratory economy size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("laboratory economy CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},fields_count{},species{},minerals{};
    std::uint64_t seed{},tick{},cadence{},identity{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(fields_count);in.field(species);in.field(minerals);
    in.field(seed);in.field(tick);in.field(cadence);in.field(identity);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       fields_count!=construction::field_count||species!=wildlife::species_count||
       minerals!=static_cast<std::uint16_t>(terrain_resources::Mineral::count)||identity!=rule_identity())
        throw std::runtime_error("unsupported laboratory economy profile");
    if(seed!=w.seed||tick!=w.tick)throw std::runtime_error("laboratory economy world identity mismatch");
    auto result=std::make_unique<Snapshot>();
    result->context={seed,tick,cadence};
    fields(in,*result);
    if(in.pos!=end||!valid(w,*result,cadence))
        throw std::runtime_error("invalid laboratory economy payload");
    return result;
}
inline void install(integrated::State& s,const Snapshot& x) {
    if(!valid(s.world,x,x.cadence))throw std::runtime_error("laboratory economy install context mismatch");
    s.farms=x.farms;s.water=x.water;s.animals=x.animals;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    s.military_stock=x.military_stock;s.strategic_decisions=x.strategic_decisions;
    s.deployments=x.deployments;s.war_effects=x.war_effects;
#endif
    s.founding=x.founding;s.cadence=x.cadence;s.laws=x.laws;
}
}
