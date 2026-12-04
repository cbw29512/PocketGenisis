#pragma once
#include "lab_world_component.hpp"
#include "../core/death_validation.hpp"
#include <algorithm>
#include <limits>
#include <vector>

namespace genesis::storage::lab_full_history {
inline constexpr std::uint32_t magic=0x484c4750; // PGLH
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t segment_capacity=64;
inline constexpr std::size_t header_bytes=4+2+2+2+2+8+8+8+2;
inline constexpr std::size_t record_bytes=lab_biology::citizen_bytes+9;
inline constexpr std::size_t segment_limit=header_bytes+segment_capacity*record_bytes+4;

struct Segment {
    std::uint64_t profile_identity{},seed{},first{};
    std::vector<DeathRecord> records;
};

inline bool valid_record(const DeathRecord& death) noexcept {
    const auto& citizen=death.citizen;
    return citizen.id>=3&&valid_pair(citizen.parent1,citizen.parent2)&&
        citizen.parent2<citizen.id&&citizen.birth_tick>0&&
        citizen.birth_tick<=death.death_tick&&
        citizen.lifespan_years>=60&&citizen.lifespan_years<=80&&
        valid_agent(citizen)&&valid_death_outcome(death);
}

inline bool valid_segment(const Segment& segment) noexcept {
    if(!segment.profile_identity||segment.records.empty()||
       segment.records.size()>segment_capacity||
       segment.first>std::numeric_limits<std::uint64_t>::max()-segment.records.size())
        return false;
    for(std::size_t i=0;i<segment.records.size();++i) {
        const auto& current=segment.records[i];
        if(!valid_record(current))return false;
        if(i) {
            const auto& previous=segment.records[i-1];
            if(current.death_tick<previous.death_tick||
               (current.death_tick==previous.death_tick&&
                current.citizen.id<=previous.citizen.id))return false;
        }
        for(std::size_t j=0;j<i;++j)
            if(segment.records[j].citizen.id==current.citizen.id)return false;
    }
    return true;
}

inline Bytes encode(const Segment& segment) {
    if(!valid_segment(segment))throw std::runtime_error("invalid full-lab history segment");
    Writer out;
    out.bytes.reserve(header_bytes+segment.records.size()*record_bytes+4);
    out.field(magic);out.field(version);out.field(lab_biology::version);
    out.field(lab_biology::rules);out.field(static_cast<std::uint16_t>(segment_capacity));
    out.field(segment.profile_identity);out.field(segment.seed);out.field(segment.first);
    out.field(static_cast<std::uint16_t>(segment.records.size()));
    for(const auto& death:segment.records) {
        lab_biology::citizen_fields(out,death.citizen);
        out.field(death.death_tick);out.field(death.cause);
    }
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>segment_limit)throw std::runtime_error("full-lab history segment too large");
    return std::move(out.bytes);
}

inline Segment decode(const Bytes& bytes,std::uint64_t expected_profile) {
    if(bytes.size()<header_bytes+record_bytes+4||bytes.size()>segment_limit)
        throw std::runtime_error("invalid full-lab history segment size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full-lab history CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},biology_version{},biology_rules{},capacity{},count{};
    Segment segment{};
    in.field(m);in.field(v);in.field(biology_version);in.field(biology_rules);
    in.field(capacity);in.field(segment.profile_identity);in.field(segment.seed);
    in.field(segment.first);in.field(count);
    if(m!=magic||v!=version||biology_version!=lab_biology::version||
       biology_rules!=lab_biology::rules||capacity!=segment_capacity||
       segment.profile_identity!=expected_profile||!count||count>segment_capacity||
       bytes.size()!=header_bytes+std::size_t(count)*record_bytes+4)
        throw std::runtime_error("unsupported full-lab history profile or length");
    segment.records.resize(count);
    for(auto& death:segment.records) {
        lab_biology::citizen_fields(in,death.citizen);
        in.field(death.death_tick);in.field(death.cause);
    }
    if(in.pos!=end||!valid_segment(segment))
        throw std::runtime_error("invalid full-lab history payload");
    return segment;
}
}
