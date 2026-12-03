#pragma once
#include "../core/annual_research.hpp"
#include "byte_codec.hpp"
#include <utility>

namespace genesis::storage::research_component {
// A lab qualification envelope for one community/technology record.
// This does not enable the integrated world checkpoint or invent a
// technology identifier mapping. The caller supplies that context.
inline constexpr std::uint32_t magic=0x52524750; // PGRR
inline constexpr std::uint16_t version=1,rules=1;
struct Context {
    std::uint64_t seed{},community{};
    std::uint16_t technology{};
    std::uint64_t year{};
    std::uint8_t maximum{};
};
inline constexpr std::size_t size=90;
inline bool valid_context(const Context& c) noexcept {
    return c.community!=0&&(c.maximum==5||c.maximum==100);
}
template<class IO,class S>
inline void scalar_fields(IO& io,S& s){
    io.field(s.last_year);io.field(s.attempts);io.field(s.failures);
    io.field(s.advances);io.field(s.level);io.field(s.historical_max);
}
template<class IO,class S>
inline void exposure_fields(IO& io,S& s){
    io.field(s.configured_ppm);io.field(s.effective_ppm);
}
inline Bytes encode(const annual_research::AnnualState& s,const Context& c){
    if(!valid_context(c)||!annual_research::valid(s,c.maximum,c.year))
        throw std::runtime_error("invalid research component state");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(rules);out.field(c.seed);
    out.field(c.community);out.field(c.technology);out.field(c.year);out.field(c.maximum);
    scalar_fields(out,s);out.field(static_cast<std::uint8_t>(s.checked));
    exposure_fields(out,s);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("research component size mismatch");
    return std::move(out.bytes);
}
inline void decode(const Bytes& bytes,const Context& c,annual_research::AnnualState& destination){
    if(!valid_context(c)||bytes.size()!=size)
        throw std::runtime_error("invalid research component context or size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};
    tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("research component CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{};Context stored{};
    in.field(m);in.field(v);in.field(law);in.field(stored.seed);in.field(stored.community);
    in.field(stored.technology);in.field(stored.year);in.field(stored.maximum);
    if(m!=magic||v!=version||law!=rules)throw std::runtime_error("unsupported research format");
    if(stored.seed!=c.seed||stored.community!=c.community||stored.technology!=c.technology||
       stored.year!=c.year||stored.maximum!=c.maximum)
        throw std::runtime_error("research component identity mismatch");
    annual_research::AnnualState candidate{};
    scalar_fields(in,candidate);std::uint8_t checked{};in.field(checked);
    if(checked>1)throw std::runtime_error("invalid research checked flag");
    candidate.checked=checked!=0;exposure_fields(in,candidate);
    if(in.pos!=end||!annual_research::valid(candidate,c.maximum,c.year))
        throw std::runtime_error("invalid research component payload");
    destination=candidate;
}
}
