#pragma once
#if !defined(PG_GARDEN_SANCTUARY_PROBE) || !defined(PG_D1000_RESEARCH_PROBE)
#error "Garden persistence requires the full mortal-research Garden profile"
#endif
#include "../core/integrated_world.hpp"
#include "byte_codec.hpp"
#include <memory>
#include <utility>

namespace genesis::storage::lab_garden {
inline constexpr std::uint32_t magic=0x47444750; // PGDG
inline constexpr std::uint16_t version=1,rules=garden::population_rules_version;
inline constexpr std::size_t fixed_bytes=73
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    +24
#endif
    ;
inline constexpr std::size_t limit=fixed_bytes+garden::pending_child_capacity*16;
struct Context {
    std::uint64_t seed{},tick{},next_citizen_id{};
    std::uint32_t descendants{},archive{};
};
struct Snapshot {Context context{};garden::State state{};};
inline Context world_context(const World& world) noexcept {
    return {world.seed,world.tick,world.next_citizen_id,
        static_cast<std::uint32_t>(world.descendant_count),
        static_cast<std::uint32_t>(world.archive_count)};
}
inline bool same_context(const Context& a,const Context& b) noexcept {
    return a.seed==b.seed&&a.tick==b.tick&&a.next_citizen_id==b.next_citizen_id&&
        a.descendants==b.descendants&&a.archive==b.archive;
}
inline bool valid(const World& world,const garden::State& state) noexcept {
    return world.descendant_count<=descendant_capacity&&world.archive_count<=history_capacity&&
        garden::valid_for_world(world,state);
}
inline std::size_t encoded_size(const garden::State& state) noexcept {
    return fixed_bytes+std::size_t(state.pending_count)*16;
}
inline Bytes encode(const World& world,const garden::State& state) {
    if(!valid(world,state))throw std::runtime_error("invalid Garden component");
    Writer out;out.bytes.reserve(encoded_size(state));
    const auto context=world_context(world);
    const auto& sanctuary=state.sanctuary;
    out.field(magic);out.field(version);out.field(rules);
    out.field(static_cast<std::uint16_t>(width));out.field(static_cast<std::uint16_t>(height));
    out.field(static_cast<std::uint16_t>(garden::pending_child_capacity));
    out.field(context.seed);out.field(context.tick);out.field(context.next_citizen_id);
    out.field(context.descendants);out.field(context.archive);
    out.field(sanctuary.x);out.field(sanctuary.y);
    out.field(sanctuary.columns);out.field(sanctuary.rows);
    out.field(static_cast<std::uint8_t>(sanctuary.phase));
    out.field(state.pending_count);out.field(state.next_birth_id);
    out.field(state.archive_count_seen);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    out.field(state.last_genesis_id);out.field(state.last_genesis_tick);out.field(state.genesis_count);
#endif
    for(std::size_t i=0;i<state.pending_count;++i) {
        out.field(state.pending[i].id);out.field(state.pending[i].adulthood_tick);
    }
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=encoded_size(state))throw std::runtime_error("Garden schema size mismatch");
    return std::move(out.bytes);
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& world) {
    if(bytes.size()<fixed_bytes||bytes.size()>limit)
        throw std::runtime_error("invalid Garden component size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("Garden component CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},capacity{};
    Context context{};std::uint8_t phase{};
    auto result=std::make_unique<Snapshot>();
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);in.field(capacity);
    in.field(context.seed);in.field(context.tick);in.field(context.next_citizen_id);
    in.field(context.descendants);in.field(context.archive);
    auto& sanctuary=result->state.sanctuary;
    in.field(sanctuary.x);in.field(sanctuary.y);
    in.field(sanctuary.columns);in.field(sanctuary.rows);in.field(phase);
    in.field(result->state.pending_count);in.field(result->state.next_birth_id);
    in.field(result->state.archive_count_seen);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    in.field(result->state.last_genesis_id);in.field(result->state.last_genesis_tick);
    in.field(result->state.genesis_count);
#endif
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       capacity!=garden::pending_child_capacity||
       result->state.pending_count>garden::pending_child_capacity||
       bytes.size()!=fixed_bytes+std::size_t(result->state.pending_count)*16)
        throw std::runtime_error("unsupported Garden component profile or length");
    sanctuary.phase=static_cast<founder_policy::Phase>(phase);
    for(std::size_t i=0;i<result->state.pending_count;++i) {
        in.field(result->state.pending[i].id);in.field(result->state.pending[i].adulthood_tick);
    }
    if(in.pos!=end||!same_context(context,world_context(world))||
       !valid(world,result->state))throw std::runtime_error("invalid Garden component payload");
    result->context=context;
    return result;
}
inline void install(integrated::State& state,const Snapshot& snapshot) {
    if(!same_context(snapshot.context,world_context(state.world))||
       !valid(state.world,snapshot.state))throw std::runtime_error("Garden install context mismatch");
    state.garden=snapshot.state;
}
} // namespace genesis::storage::lab_garden
