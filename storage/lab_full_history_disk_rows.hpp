#pragma once
#include "lab_full_history_segment.hpp"
#include "posix_io.hpp"
#include <algorithm>
#include <cerrno>
#include <limits>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace genesis::storage::lab_full_history {
inline Bytes disk_row(const DeathRecord& death) {
    if(!valid_record(death))throw std::runtime_error("invalid full-lab disk history row");
    Writer out;
    out.bytes.reserve(record_bytes+4);
    lab_biology::citizen_fields(out,death.citizen);
    out.field(death.death_tick);out.field(death.cause);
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
inline void write_disk_row(int fd,const DeathRecord& death) {
    const auto bytes=disk_row(death);
    const auto start=disk_row_offset(death.citizen.id);
    std::size_t done=0;
    while(done<bytes.size()) {
        const auto n=::pwrite(fd,bytes.data()+done,bytes.size()-done,
                              start+static_cast<off_t>(done));
        if(n<0&&errno==EINTR)continue;
        if(n<=0)throw io_error("write full-lab history scratch row");
        done+=static_cast<std::size_t>(n);
    }
}
inline bool read_disk_row(int fd,std::uint64_t id,DeathRecord& result) {
    Bytes bytes(disk_row_size());
    const auto start=disk_row_offset(id);
    std::size_t done=0;
    while(done<bytes.size()) {
        const auto n=::pread(fd,bytes.data()+done,bytes.size()-done,
                             start+static_cast<off_t>(done));
        if(n<0&&errno==EINTR)continue;
        if(n<0)throw io_error("read full-lab history scratch row");
        if(n==0)throw std::runtime_error("truncated full-lab history scratch index");
        done+=static_cast<std::size_t>(n);
    }
    if(std::all_of(bytes.begin(),bytes.end(),[](std::uint8_t value){return value==0;}))
        return false;
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full-lab history scratch CRC mismatch");
    Reader in{bytes,0,end};DeathRecord candidate{};
    lab_biology::citizen_fields(in,candidate.citizen);
    in.field(candidate.death_tick);in.field(candidate.cause);
    if(in.pos!=end||candidate.citizen.id!=id||!valid_record(candidate))
        throw std::runtime_error("invalid full-lab history scratch identity");
    result=candidate;
    return true;
}
template<class Visit> inline bool visit_disk_rows(int fd,
        const std::vector<std::uint64_t>& ids,std::uint64_t count,const Visit& visitor) {
    if(ids.size()!=count)throw std::runtime_error("full-lab history ID directory count mismatch");
    auto ordered=ids;
    std::sort(ordered.begin(),ordered.end());
    if(std::adjacent_find(ordered.begin(),ordered.end())!=ordered.end())
        throw std::runtime_error("duplicate full-lab history ID directory entry");
    std::uint64_t visited=0;
    for(const auto id:ordered) {
        DeathRecord row{};
        if(!read_disk_row(fd,id,row))
            throw std::runtime_error("full-lab history ID directory points to an empty row");
        ++visited;
        if(!visitor(row))return false;
    }
    if(visited!=count)throw std::runtime_error("full-lab history scratch count mismatch");
    return true;
}
}
