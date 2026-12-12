#pragma once
#include "lab_full_history_segment.hpp"
#include <sys/types.h>
namespace genesis::storage::lab_full_history {
inline Bytes disk_row(const DeathRecord& death) {
    if(!valid_record(death))throw std::runtime_error("invalid full-lab disk history row");
    Writer out;
    out.bytes.reserve(record_bytes+4);
    lab_biology::death_fields(out,death);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=record_bytes+4)
        throw std::runtime_error("full-lab disk history wire size mismatch");
    return std::move(out.bytes);
}
// Fixed wire width follows the versioned Citizen codec, not a fabricated
// valid death record. A synthetic Founder birth is illegal in the Genesis
// origin profile and must never be needed just to calculate a byte count.
inline constexpr std::size_t disk_row_size() noexcept {return record_bytes+4;}
inline off_t disk_row_offset(std::uint64_t id) {
    const auto size=static_cast<std::uint64_t>(disk_row_size());
    const auto maximum=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
    if(id<3||!size||size>maximum||(id-3)>(maximum-size)/size)
        throw std::runtime_error("full-lab disk history offset exhausted");
    return static_cast<off_t>((id-3)*size);
}
inline bool decode_disk_row(const Bytes& bytes,std::uint64_t id,DeathRecord& result) {
    if(bytes.size()!=disk_row_size())throw std::runtime_error("invalid full-lab history row length");
    if(std::all_of(bytes.begin(),bytes.end(),[](std::uint8_t value){return value==0;}))
        return false;
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full-lab history scratch CRC mismatch");
    Reader in{bytes,0,end};DeathRecord candidate{};
    lab_biology::death_fields(in,candidate);
    if(in.pos!=end||candidate.citizen.id!=id||!valid_record(candidate))
        throw std::runtime_error("invalid full-lab history scratch identity");
    result=candidate;
    return true;
}
using PrefixCauses=std::array<std::uint64_t,death_cause_count>;
inline constexpr std::size_t prefix_row_bytes=8*(2+death_cause_count)+4;
inline off_t prefix_offset(std::uint64_t count) {
    const auto maximum=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
    if(count>(maximum-prefix_row_bytes)/prefix_row_bytes)
        throw std::runtime_error("full-lab prefix scratch offset exhausted");
    return static_cast<off_t>(count*prefix_row_bytes);
}
inline Bytes prefix_bytes(std::uint64_t count,std::uint64_t fingerprint,const PrefixCauses& causes) {
    Writer out;out.bytes.reserve(prefix_row_bytes);
    out.field(count);out.field(fingerprint);
    for(auto cause:causes)out.field(cause);
    out.field(crc32(out.bytes,out.bytes.size()));
    return std::move(out.bytes);
}
inline bool valid_prefix_bytes(const Bytes& bytes,std::uint64_t count,std::uint64_t fingerprint,
                               const PrefixCauses& causes) {
    if(bytes.size()!=prefix_row_bytes)throw std::runtime_error("invalid full-lab prefix row length");
    if(std::all_of(bytes.begin(),bytes.end(),[](auto b){return b==0;}))return false;
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("full-lab history prefix CRC mismatch");
    Reader in{bytes,0,end};std::uint64_t stored{},hash{};PrefixCauses totals{};
    in.field(stored);in.field(hash);
    for(auto& cause:totals)in.field(cause);
    return in.pos==end&&stored==count&&hash==fingerprint&&totals==causes;
}
inline std::uint64_t scratch_bytes(std::uint64_t next_id) {
    if(next_id<3)throw std::runtime_error("invalid full-lab history identity bound");
    const auto rows=next_id-3,size=static_cast<std::uint64_t>(disk_row_size());
    const auto maximum=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
    if(rows&&size>maximum/rows)throw std::runtime_error("full-lab history scratch offset exhausted");
    return rows*size;
}
}
