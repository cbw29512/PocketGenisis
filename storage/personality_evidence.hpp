#pragma once
#include "../core/personality_event_replay.hpp"
#include "world_identity.hpp"

namespace genesis::storage::personality_evidence {
namespace d=personality_development;
inline constexpr std::uint32_t magic=0x45504750; // PGPE
inline constexpr std::uint16_t version=1,law=d::version;
inline constexpr std::size_t size=4+2+2+16+8+8+32+4+12+3+4;
struct Context {
    world_identity::Identity world{};
    std::uint64_t profile{},seed{};
};
// Validate the record's own arithmetic, separately from lifetime continuity.
// Source existence and participation are NOT authenticated by this codec.
inline bool valid(const d::Receipt& r,std::uint64_t seed) noexcept {
    if(!r.valid||!r.source.sequence)return false;
    d::State previous{r.source.pixel_id,r.before,r.before,r.source.sequence-1,0};
    return d::replay(previous,r,seed);
}
inline Bytes encode(const Context& c,const d::Receipt& r){
    if(!world_identity::valid(c.world)||!c.profile||!valid(r,c.seed))
        throw std::runtime_error("invalid personality evidence");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(law);
    for(auto byte:c.world.uuid)out.field(byte);
    out.field(c.profile);out.field(c.seed);
    const auto& e=r.source;
    out.field(e.pixel_id);out.field(e.event_id);out.field(e.tick);out.field(e.sequence);
    out.field(e.experience);out.field(e.impact);
    out.field(static_cast<std::uint8_t>(e.significance));
    out.field(static_cast<std::uint8_t>(r.roll));
    for(auto trait:r.before)out.field(trait);
    for(auto trait:r.after)out.field(trait);
    out.field(static_cast<std::uint8_t>(r.trait));
    out.field(static_cast<std::uint8_t>(r.requested_delta+10));
    out.field(static_cast<std::uint8_t>(r.applied_delta+10));
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("personality evidence size mismatch");
    return out.bytes;
}
inline d::Receipt decode(const Bytes& bytes,const Context& expected){
    if(bytes.size()!=size||!world_identity::valid(expected.world)||!expected.profile)
        throw std::runtime_error("invalid personality evidence size or context");
    Reader tail{bytes,size-4,size};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,size-4))throw std::runtime_error("personality evidence CRC mismatch");
    Reader in{bytes,0,size-4};
    std::uint32_t m{};std::uint16_t v{},l{};
    world_identity::Uuid uuid{};std::uint64_t profile{},seed{};
    in.field(m);in.field(v);in.field(l);
    for(auto& byte:uuid)in.field(byte);
    in.field(profile);in.field(seed);
    if(m!=magic||v!=version||l!=law||uuid!=expected.world.uuid||
       profile!=expected.profile||seed!=expected.seed)
        throw std::runtime_error("personality evidence world or rule mismatch");
    d::Receipt r{};auto& e=r.source;
    in.field(e.pixel_id);in.field(e.event_id);in.field(e.tick);in.field(e.sequence);
    in.field(e.experience);in.field(e.impact);
    std::uint8_t significance{},roll{},trait{},requested{},applied{};
    in.field(significance);in.field(roll);
    for(auto& value:r.before)in.field(value);
    for(auto& value:r.after)in.field(value);
    in.field(trait);in.field(requested);in.field(applied);
    if(requested>20||applied>20||trait>unsigned(d::p::trait_count))
        throw std::runtime_error("invalid personality evidence delta or trait");
    // This is the record's asserted admission, not independent verification.
    e.verified_participation=true;e.significance=significance;
    r.valid=true;r.roll=roll;r.trait=static_cast<d::p::Trait>(trait);
    r.requested_delta=int(requested)-10;r.applied_delta=int(applied)-10;
    if(in.pos!=size-4||!valid(r,seed))throw std::runtime_error("invalid personality evidence payload");
    return r;
}
}
