#pragma once
#include "lab_citizen_fields.hpp"
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "../core/family_rules.hpp"
#endif
#include "history_validation.hpp"
#include <memory>
#include <utility>

namespace genesis::storage::lab_biology {
inline constexpr std::uint32_t magic=0x424c4750; // PGLB
#ifdef PG_PHYSICAL_SURFACE_PROBE
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
// Unified biology appends actual Teacher paid-time counter; reject older
// layouts rather than silently shifting persistent Citizen/death fields.
inline constexpr std::uint16_t version=33;
#elif defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT)
inline constexpr std::uint16_t version=7;
#elif defined(PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT)
inline constexpr std::uint16_t version=6;
#else
inline constexpr std::uint16_t version=5;
#endif
#elif defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT)
inline constexpr std::uint16_t version=4;
#elif defined(PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT)
inline constexpr std::uint16_t version=3;
#else
inline constexpr std::uint16_t version=2;
#endif
inline constexpr std::size_t surface_bytes=3+std::size_t(width)*height*3;
#else
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t surface_bytes=0;
#endif
#if defined(PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT)
// Reject component-only cross-treatment restores as well as full saves.
inline constexpr std::uint16_t base_rules=200+family_rules::version;
#elif defined(PG_LAB_FAMILY_WINDOW_EXPERIMENT)
inline constexpr std::uint16_t base_rules=100+family_rules::version;
#elif defined(PG_LAB_PRIMITIVE_MORTALITY)
inline constexpr std::uint16_t base_rules=2;
#else
inline constexpr std::uint16_t base_rules=1;
#endif
#ifdef PG_LAB_SANCTUARY_RESOURCE_FIX
inline constexpr std::uint16_t sanctuary_rules=1000+base_rules;
#else
inline constexpr std::uint16_t sanctuary_rules=base_rules;
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
inline constexpr std::uint16_t hazard_rules=4000+sanctuary_rules;
#elif defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
inline constexpr std::uint16_t hazard_rules=2000+sanctuary_rules;
#else
inline constexpr std::uint16_t hazard_rules=sanctuary_rules;
#endif
#ifdef PG_LAB_OLD_AGE_THRESHOLD_EXPERIMENT
inline constexpr std::uint16_t rules=8000+hazard_rules;
#else
inline constexpr std::uint16_t rules=hazard_rules;
#endif
inline constexpr std::size_t fixed_bytes=4+2+2+2+2+2+2+8*4+
    stream_count*8+std::size_t(width)*height*8+surface_bytes+
    2*citizen_bytes+3*2+7*8+4
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +8
#endif
    ;
inline constexpr std::size_t limit=fixed_bytes+descendant_capacity*citizen_bytes+
    history_capacity*(citizen_bytes+death_suffix_bytes)+pregnancy_capacity*24;

template<class IO,class W> inline void world_fields(IO& io,W& w) {
    io.field(w.seed);io.field(w.tick);io.field(w.next_citizen_id);io.field(w.lost_gestations);
#ifdef PG_PHYSICAL_SURFACE_PROBE
    io.field(w.sea_level);io.field(w.surface_rules);
#endif
    for(auto& rng:w.streams)io.field(rng.state);
    for(auto& tile:w.tiles) {
        io.field(tile.food);io.field(tile.wood);io.field(tile.water);io.field(tile.stone);
#ifdef PG_PHYSICAL_SURFACE_PROBE
        io.field(tile.surface);io.field(tile.water_body_id);
#endif
    }
    for(auto& founder:w.founders)citizen_fields(io,founder);
    io.count(w.descendant_count,descendant_capacity);
    for(std::size_t i=0;i<w.descendant_count;++i)citizen_fields(io,w.descendants[i]);
    io.count(w.archive_count,history_capacity);
    for(std::size_t i=0;i<w.archive_count;++i) {
        death_fields(io,w.archive[i]);
    }
    io.count(w.pregnancy_count,pregnancy_capacity);
    for(std::size_t i=0;i<w.pregnancy_count;++i) {
        auto& pregnancy=w.pregnancies[i];
        io.field(pregnancy.parent1);io.field(pregnancy.parent2);io.field(pregnancy.due_tick);
    }
    auto& supplies=w.supplies;
    io.field(supplies.gathered_food);io.field(supplies.gathered_water);
    io.field(supplies.consumed_food);io.field(supplies.consumed_water);
    io.field(supplies.shared_food);io.field(supplies.shared_water);io.field(supplies.spoiled_food);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(supplies.community_ration_food);
#endif
}
inline bool valid(const World& world) noexcept {
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    if(world.supplies.external_dead_food||world.supplies.external_dead_water)return false;
#endif
    return valid_population(world)&&portable::valid_ledger(world);
}
template<class Index> inline bool valid_external(const World& world,const Index& history,
        [[maybe_unused]] GenesisChronology* summary=nullptr) {
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    if(world.supplies.external_dead_food!=history.dead_food()||
       world.supplies.external_dead_water!=history.dead_water())return false;
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    // Until a bounded generation ledger is qualified, enforce the full
    // chronology on both
    // direct encode and decode, not only the outer checkpoint restore.
    return valid_history_view(world,history,summary)&&portable::valid_ledger(world);
#else
    return valid_resident_history(world,history)&&portable::valid_ledger(world);
#endif
}
inline std::size_t encoded_size(const World& world) {
    return fixed_bytes+world.descendant_count*citizen_bytes+
        world.archive_count*(citizen_bytes+death_suffix_bytes)+world.pregnancy_count*24;
}
inline void write_header(Writer& out) {
    out.field(magic);out.field(version);out.field(rules);
    out.field(width);out.field(height);
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
}
inline Bytes encode(const World& world) {
    if(!valid(world))throw std::runtime_error("invalid lab biological world");
    Writer out;const auto bytes=encoded_size(world);out.bytes.reserve(bytes);
    write_header(out);world_fields(out,world);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=bytes)throw std::runtime_error("lab biology schema size mismatch");
    return std::move(out.bytes);
}
template<class Index> inline Bytes encode_external(const World& world,const Index& history,GenesisChronology* summary=nullptr) {
    if(!valid_external(world,history,summary))
        throw std::runtime_error("invalid lab biological world with external history");
    Writer out;const auto bytes=encoded_size(world);out.bytes.reserve(bytes);
    write_header(out);world_fields(out,world);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=bytes)throw std::runtime_error("lab biology schema size mismatch");
    return std::move(out.bytes);
}
inline void read_header(Reader& in) {
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},history{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(history);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       active!=descendant_capacity||history!=history_capacity)
        throw std::runtime_error("incompatible biological component profile");
}
inline Bytes checked_payload(const Bytes& bytes) {
    if(bytes.size()<fixed_bytes||bytes.size()>limit)
        throw std::runtime_error("invalid biological component size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("biological component CRC mismatch");
    return Bytes(bytes.begin(),bytes.begin()+static_cast<std::ptrdiff_t>(end));
}
inline std::unique_ptr<World> decode(const Bytes& bytes,std::uint64_t seed,std::uint64_t tick) {
    const auto payload=checked_payload(bytes);
    Reader in{payload,0,payload.size()};read_header(in);
    auto world=std::make_unique<World>();world_fields(in,*world);
    if(in.pos!=payload.size()||world->seed!=seed||world->tick!=tick||!valid(*world))
        throw std::runtime_error("invalid biological component payload or identity");
    return world;
}
template<class Index> inline std::unique_ptr<World> decode_external(
    const Bytes& bytes,std::uint64_t seed,std::uint64_t tick,const Index& history,
    GenesisChronology* summary=nullptr) {
    const auto payload=checked_payload(bytes);
    Reader in{payload,0,payload.size()};read_header(in);
    auto world=std::make_unique<World>();world_fields(in,*world);
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    world->supplies.external_dead_food=history.dead_food();
    world->supplies.external_dead_water=history.dead_water();
#endif
    if(in.pos!=payload.size()||world->seed!=seed||world->tick!=tick||
       !valid_external(*world,history,summary))
        throw std::runtime_error("invalid biological component payload or external identity");
    return world;
}
}
