#pragma once
#include "../core/injury_episode_ledger.hpp"
#include "byte_codec.hpp"
#include <utility>

namespace genesis::storage::injury_component {
// Independent candidate component: explicit little-endian fields, no
// object-image serialization. Health belongs to the caller's Citizen.
static_assert(sizeof(unsigned)==4,"wound component requires 32-bit unsigned fields");
inline constexpr std::uint32_t magic=0x444e5750; // PWND
inline constexpr std::uint16_t version=2;
inline constexpr std::size_t header_bytes=4+2+2+8*6+2;
inline constexpr std::size_t episode_bytes=8*7+4+1+4*5+1;
template<class IO,class E>
inline void episode_fields(IO& io,E& e){
    io.field(e.pixel);io.field(e.event);io.field(e.start);io.field(e.due);
    io.field(e.rule);io.field(e.source);io.field(e.severity);io.field(e.wound_points);
    io.field(e.care_level);io.field(e.winning_faces);io.field(e.status);
    io.field(e.assessed_tick);io.field(e.treatment_tick);io.field(e.provider);io.field(e.assessment_roll);
}
template<std::size_t N>
inline bool valid(const injury::WoundLedger<N>& w,std::uint64_t pixel,
                  std::uint64_t tick,unsigned health) noexcept {
    unsigned points{};
    if(pixel<3||(w.pixel&&w.pixel!=pixel)||w.last_tick>tick||
       !injury::wound_total(w,health,points))return false;
    for(std::size_t i=0;i<w.count;++i)
        if(w.active[i].assessed_tick>tick||w.active[i].treatment_tick>tick)return false;
    return true;
}
template<std::size_t N>
inline Bytes encode(const injury::WoundLedger<N>& w,std::uint64_t seed,
                    std::uint64_t pixel,std::uint64_t tick,unsigned health){
    if(!valid(w,pixel,tick,health))throw std::runtime_error("invalid wound component state");
    Writer out;
    out.bytes.reserve(header_bytes+w.count*episode_bytes+4);
    out.field(magic);out.field(version);out.field(static_cast<std::uint16_t>(N));
    out.field(seed);out.field(pixel);out.field(tick);
    out.field(w.pixel);out.field(w.last_tick);out.field(w.last_event);
    out.count(w.count,N);
    for(std::size_t i=0;i<w.count;++i)episode_fields(out,w.active[i]);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=header_bytes+w.count*episode_bytes+4)
        throw std::runtime_error("wound component size mismatch");
    return std::move(out.bytes);
}
template<std::size_t N>
inline injury::WoundLedger<N> decode(const Bytes& bytes,std::uint64_t seed,
        std::uint64_t pixel,std::uint64_t tick,unsigned health){
    if(bytes.size()<header_bytes+4||bytes.size()>header_bytes+N*episode_bytes+4)
        throw std::runtime_error("invalid wound component length");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};
    std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("wound component CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},cap{};
    std::uint64_t saved_seed{},saved_pixel{},saved_tick{};
    in.field(m);in.field(v);in.field(cap);
    in.field(saved_seed);in.field(saved_pixel);in.field(saved_tick);
    if(m!=magic||v!=version||cap!=N||saved_seed!=seed||
       saved_pixel!=pixel||saved_tick!=tick)
        throw std::runtime_error("wound component identity mismatch");
    injury::WoundLedger<N> w{};
    in.field(w.pixel);in.field(w.last_tick);in.field(w.last_event);
    in.count(w.count,N);
    if(end!=header_bytes+w.count*episode_bytes)
        throw std::runtime_error("wound component count mismatch");
    for(std::size_t i=0;i<w.count;++i)episode_fields(in,w.active[i]);
    if(in.pos!=end||!valid(w,pixel,tick,health))
        throw std::runtime_error("invalid decoded wound state");
    return w;
}
}
