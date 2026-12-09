#pragma once
#ifndef PG_ANNUAL_WORLD_EVENT_PROBE
#error "Annual event component codec requires its explicit laboratory profile"
#endif
#include "../core/exceptional_fall.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::annual_event_component {
// Standalone qualification envelope only. It deliberately does not
// admit a full integrated checkpoint or enable an official-world codec.
inline constexpr std::uint32_t magic=0x45414750; // PGAE
inline constexpr std::uint16_t version=1;
#ifdef PG_LAB_SPECTRUM_EXPERIMENT
// Bind the standalone component to the same effect policy revision.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr std::uint16_t rules=100+annual_policy::version+spectrum_impact::version;
#else
inline constexpr std::uint16_t rules=1+annual_policy::version;
#endif
#else
inline constexpr std::uint16_t rules=1;
#endif
inline constexpr std::size_t size=4+2+2+8+8+5*8+26+
    std::size_t(width)*height*4+4;
// Fixed-width scalar order; no raw object layout, caches or pointers.
template<class IO,class State>
inline void fields(IO& io,State& s){
    io.field(s.evaluated_year);io.field(s.events);io.field(s.delivered);
    io.field(s.food_lost);io.field(s.wood_lost);
    auto& e=s.scheduled;
    io.field(e.year);io.field(e.tick);io.field(e.kind);
    io.field(e.tile);io.field(e.units);io.field(e.roll);io.field(e.severity);
    for(auto& iron:s.meteoritic_iron)io.field(iron);
}
inline Bytes encode(const exceptional::State& state,std::uint64_t seed,std::uint64_t tick){
    if(!exceptional::valid_for_seed(state,seed,tick))
        throw std::runtime_error("invalid annual event component");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(rules);
    out.field(seed);out.field(tick);fields(out,state);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("annual event component size mismatch");
    return std::move(out.bytes);
}
// Decode into scratch and publish only after exact size, checksum,
// profile identity, world context and semantic validation all succeed.
inline void decode(const Bytes& bytes,std::uint64_t seed,std::uint64_t tick,
                   exceptional::State& destination){
    if(bytes.size()!=size)throw std::runtime_error("invalid annual event component size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};
    tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("annual event component CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{},law{};
    std::uint64_t stored_seed{},stored_tick{};
    in.field(m);in.field(v);in.field(law);in.field(stored_seed);in.field(stored_tick);
    if(m!=magic||v!=version||law!=rules)
        throw std::runtime_error("unsupported annual event component");
    if(stored_seed!=seed||stored_tick!=tick)
        throw std::runtime_error("annual event world context mismatch");
    exceptional::State candidate{};fields(in,candidate);
    if(in.pos!=end||!exceptional::valid_for_seed(candidate,seed,tick))
        throw std::runtime_error("invalid annual event payload");
    destination=candidate;
}
}
