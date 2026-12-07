#pragma once
#include "../core/hazard_death.hpp"
#include "world_identity.hpp"

namespace genesis::storage::hazard_death_evidence {
// Independent candidate evidence format, not a replacement for DeathRecord.
inline constexpr std::uint32_t magic=0x44484750; // PGHD
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t size=4+2+16+8+8+24+4+4+4;
struct Context {
    world_identity::Identity world{};
    std::uint64_t profile{},seed{};
};
template<class Codec,class Record>
inline void fields(Codec& codec,Record& r){
    codec.field(r.event_id);codec.field(r.tick);codec.field(r.pixel_id);
    codec.field(r.x);codec.field(r.y);codec.field(r.cause);
    codec.field(r.health_before);codec.field(r.health_after);codec.field(r.damage);
}
inline Bytes encode(const Context& context,const hazard_death::Record& record){
    if(!world_identity::valid(context.world)||!context.profile||!hazard_death::valid(record))
        throw std::runtime_error("invalid hazard fatality evidence");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);
    for(auto b:context.world.uuid)out.field(b);
    out.field(context.profile);out.field(context.seed);
    fields(out,record);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("hazard fatality evidence size mismatch");
    return out.bytes;
}
inline hazard_death::Record decode(const Bytes& bytes,const Context& expected){
    if(!world_identity::valid(expected.world)||!expected.profile||bytes.size()!=size)
        throw std::runtime_error("invalid hazard fatality context or size");
    Reader tail{bytes,size-4,size};std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,size-4))throw std::runtime_error("hazard fatality CRC mismatch");
    Reader in{bytes,0,size-4};std::uint32_t m{};std::uint16_t v{};
    world_identity::Uuid uuid{};std::uint64_t profile{},seed{};
    in.field(m);in.field(v);
    for(auto& b:uuid)in.field(b);
    in.field(profile);in.field(seed);
    if(m!=magic||v!=version||uuid!=expected.world.uuid||
       profile!=expected.profile||seed!=expected.seed)
        throw std::runtime_error("hazard fatality world or schema mismatch");
    hazard_death::Record record{};fields(in,record);
    if(in.pos!=size-4||!hazard_death::valid(record))
        throw std::runtime_error("invalid hazard fatality payload");
    return record;
}
}
