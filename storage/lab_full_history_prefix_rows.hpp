#pragma once
#include "lab_full_history_disk_rows.hpp"
#include <array>

namespace genesis::storage::lab_full_history {
// Derived scratch data, rebuilt from immutable history on every load.
// One sparse row at each committed prefix count; no lifetime RAM directory.
using PrefixCauses=std::array<std::uint64_t,death_cause_count>;
inline constexpr std::size_t prefix_row_bytes=8*(2+death_cause_count)+4;
inline off_t prefix_offset(std::uint64_t count) {
    const auto maximum=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
    if(count>(maximum-prefix_row_bytes)/prefix_row_bytes)
        throw std::runtime_error("full-lab prefix scratch offset exhausted");
    return static_cast<off_t>(count*prefix_row_bytes);
}
inline void write_prefix(int fd,std::uint64_t count,std::uint64_t fingerprint,
                         const PrefixCauses& causes) {
    Writer out;out.bytes.reserve(prefix_row_bytes);
    out.field(count);out.field(fingerprint);
    for(auto cause:causes)out.field(cause);
    out.field(crc32(out.bytes,out.bytes.size()));
    const auto start=prefix_offset(count);
    std::size_t done=0;
    while(done<out.bytes.size()){
        const auto n=::pwrite(fd,out.bytes.data()+done,out.bytes.size()-done,
                              start+static_cast<off_t>(done));
        if(n<0&&errno==EINTR)continue;
        if(n<=0)throw io_error("write full-lab history prefix");
        done+=static_cast<std::size_t>(n);
    }
}
inline bool read_prefix(int fd,std::uint64_t count,std::uint64_t fingerprint,
                        const PrefixCauses& causes) {
    Bytes bytes(prefix_row_bytes);
    const auto start=prefix_offset(count);
    std::size_t done=0;
    while(done<bytes.size()){
        const auto n=::pread(fd,bytes.data()+done,bytes.size()-done,
                             start+static_cast<off_t>(done));
        if(n<0&&errno==EINTR)continue;
        if(n<0)throw io_error("read full-lab history prefix");
        if(!n)return false;
        done+=static_cast<std::size_t>(n);
    }
    if(std::all_of(bytes.begin(),bytes.end(),[](auto b){return b==0;}))return false;
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("full-lab history prefix CRC mismatch");
    Reader in{bytes,0,end};std::uint64_t stored{},hash{};PrefixCauses totals{};
    in.field(stored);in.field(hash);
    for(auto& cause:totals)in.field(cause);
    return in.pos==end&&stored==count&&hash==fingerprint&&totals==causes;
}
}
