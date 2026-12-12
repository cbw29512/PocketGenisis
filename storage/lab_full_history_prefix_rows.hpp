#pragma once
#include "lab_full_history_disk_rows.hpp"
#include <array>

namespace genesis::storage::lab_full_history {
// Derived scratch data, rebuilt from immutable history on every load.
// One sparse row at each committed prefix count; no lifetime RAM directory.
inline void write_prefix(int fd,std::uint64_t count,std::uint64_t fingerprint,
                         const PrefixCauses& causes) {
    auto bytes=prefix_bytes(count,fingerprint,causes);
    const auto start=prefix_offset(count);
    std::size_t done=0;
    while(done<bytes.size()){
        const auto n=::pwrite(fd,bytes.data()+done,bytes.size()-done,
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
    return valid_prefix_bytes(bytes,count,fingerprint,causes);
}
}
