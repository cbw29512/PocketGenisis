#pragma once
#include "../core/injury_runtime.hpp"
#include "injury_episode_component.hpp"

namespace genesis::storage::injury_registry {
inline constexpr std::uint32_t magic=0x47525750; // PWRG
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr std::uint16_t version=2; // retained care levels change episode semantics
#else
inline constexpr std::uint16_t version=1;
#endif
// Wire capacity is derived from the existing positive wound-point invariant.
inline constexpr std::size_t envelope_bytes=4+2+8+8+2+4;
inline constexpr std::size_t patient_prefix_bytes=8+4;
inline constexpr std::size_t max_patient_bytes=patient_prefix_bytes+
    injury_component::header_bytes+injury::runtime::wound_capacity*injury_component::episode_bytes+4;
inline constexpr std::size_t max_bytes=envelope_bytes+descendant_capacity*max_patient_bytes;
static_assert(descendant_capacity<=UINT16_MAX,"recovery registry count exceeds wire width");
inline Bytes encode(const injury::runtime::Registry& registry,const World& w){
    if(!injury::runtime::valid(registry,w))throw std::runtime_error("invalid recovery registry");
    // The validated active counts determine the exact wire allocation.
    std::size_t size=envelope_bytes;
    for(const auto& l:registry.patients)
        size+=patient_prefix_bytes+injury_component::header_bytes+
            l.active.size()*injury_component::episode_bytes+4;
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(w.seed);out.field(w.tick);
    out.count(registry.patients.size(),descendant_capacity);
    for(const auto& l:registry.patients){
        const auto* c=live_citizen(w,l.pixel);
        const auto bytes=injury_component::encode(injury::runtime::stage(l),w.seed,l.pixel,w.tick,c->health);
        out.field(l.pixel);out.field(static_cast<std::uint32_t>(bytes.size()));
        out.bytes.insert(out.bytes.end(),bytes.begin(),bytes.end());
    }
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("recovery registry size mismatch");
    return std::move(out.bytes);
}
inline injury::runtime::Registry decode(const Bytes& bytes,const World& w){
    if(bytes.size()<envelope_bytes||bytes.size()>max_bytes||
       w.descendant_count>descendant_capacity)
        throw std::runtime_error("invalid recovery registry size or population");
    const auto end=bytes.size()-4;Reader tail{bytes,end,bytes.size()};
    std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("recovery registry CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{};
    std::uint64_t seed{},tick{};std::size_t count{};
    in.field(m);in.field(v);in.field(seed);in.field(tick);
    in.count(count,w.descendant_count);
    if(m!=magic||v!=version||seed!=w.seed||tick!=w.tick)
        throw std::runtime_error("recovery registry identity mismatch");
    constexpr auto minimum_patient=patient_prefix_bytes+injury_component::header_bytes+4;
    if(count>(end-in.pos)/minimum_patient)
        throw std::runtime_error("recovery registry count exceeds available payload");
    injury::runtime::Registry result;result.patients.reserve(count);
    for(std::size_t i=0;i<count;++i){
        std::uint64_t pixel{};std::uint32_t length{};
        in.field(pixel);in.field(length);
        const auto* c=live_citizen(w,pixel);
        if(pixel<3||!c||!c->health||length>end-in.pos||
           length>injury_component::header_bytes+injury::runtime::wound_capacity*injury_component::episode_bytes+4)
            throw std::runtime_error("invalid recovery registry patient");
        const auto first=bytes.begin()+static_cast<std::ptrdiff_t>(in.pos);
        const auto staged=injury_component::decode<injury::runtime::wound_capacity>(
            Bytes(first,first+length),seed,pixel,tick,c->health);
        if(staged.pixel!=pixel)throw std::runtime_error("missing recovery ledger identity");
        injury::runtime::Ledger ledger{};
        if(!injury::runtime::reserve_commit(ledger,staged.count))
            throw std::runtime_error("recovery patient allocation failed");
        injury::runtime::commit_reserved(ledger,staged);
        result.patients.push_back(std::move(ledger));in.pos+=length;
    }
    if(in.pos!=end||!injury::runtime::valid(result,w))
        throw std::runtime_error("invalid recovery registry payload");
    return result;
}
}
