#pragma once
#include "../core/injury_runtime.hpp"
#include "injury_episode_component.hpp"

namespace genesis::storage::injury_registry {
inline constexpr std::uint32_t magic=0x47525750; // PWRG
inline constexpr std::uint16_t version=1;
inline Bytes encode(const injury::runtime::Registry& registry,const World& w){
    if(!injury::runtime::valid(registry,w))throw std::runtime_error("invalid recovery registry");
    Writer out;out.field(magic);out.field(version);out.field(w.seed);out.field(w.tick);
    out.count(registry.patients.size(),descendant_capacity);
    for(const auto& l:registry.patients){
        const auto* c=live_citizen(w,l.pixel);
        const auto bytes=injury_component::encode(l,w.seed,l.pixel,w.tick,c->health);
        out.field(l.pixel);out.field(static_cast<std::uint32_t>(bytes.size()));
        out.bytes.insert(out.bytes.end(),bytes.begin(),bytes.end());
    }
    out.field(crc32(out.bytes,out.bytes.size()));return std::move(out.bytes);
}
inline injury::runtime::Registry decode(const Bytes& bytes,const World& w){
    constexpr std::size_t minimum=4+2+8+8+2+4;
    if(bytes.size()<minimum)throw std::runtime_error("truncated recovery registry");
    const auto end=bytes.size()-4;Reader tail{bytes,end,bytes.size()};
    std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("recovery registry CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{};
    std::uint64_t seed{},tick{};std::size_t count{};
    in.field(m);in.field(v);in.field(seed);in.field(tick);
    in.count(count,w.descendant_count);
    if(m!=magic||v!=version||seed!=w.seed||tick!=w.tick)
        throw std::runtime_error("recovery registry identity mismatch");
    injury::runtime::Registry result;result.patients.reserve(count);
    for(std::size_t i=0;i<count;++i){
        std::uint64_t pixel{};std::uint32_t length{};
        in.field(pixel);in.field(length);
        const auto* c=live_citizen(w,pixel);
        if(pixel<3||!c||!c->health||length>end-in.pos||
           length>injury_component::header_bytes+99*injury_component::episode_bytes+4)
            throw std::runtime_error("invalid recovery registry patient");
        const auto first=bytes.begin()+static_cast<std::ptrdiff_t>(in.pos);
        auto ledger=injury_component::decode<99>(Bytes(first,first+length),seed,pixel,tick,c->health);
        if(ledger.pixel!=pixel)throw std::runtime_error("missing recovery ledger identity");
        result.patients.push_back(std::move(ledger));in.pos+=length;
    }
    if(in.pos!=end||!injury::runtime::valid(result,w))
        throw std::runtime_error("invalid recovery registry payload");
    return result;
}
}
