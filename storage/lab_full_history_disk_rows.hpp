#pragma once
#include "lab_full_history_row_codec.hpp"
#include "posix_io.hpp"
#include <algorithm>
#include <cerrno>
#include <limits>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace genesis::storage::lab_full_history {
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
    return decode_disk_row(bytes,id,result);
}
template<class Visit> inline bool visit_disk_rows(int fd,
        std::uint64_t next_id,std::uint64_t count,const Visit& visitor) {
    if(next_id<3||count>next_id-3)
        throw std::runtime_error("full-lab history ID range mismatch");
    // Dense lifetime IDs already address the disk rows directly. Visit in
    // increasing ID order, skipping bounded resident gaps, without sorting
    // or allocating a second lifetime-sized directory.
    std::uint64_t visited=0;
    for(std::uint64_t id=3;id<next_id;++id) {
        DeathRecord row{};
        if(!read_disk_row(fd,id,row))continue;
        if(visited==count)throw std::runtime_error("unexpected full-lab history scratch row");
        ++visited;
        if(!visitor(row))return false;
    }
    if(visited!=count)throw std::runtime_error("full-lab history scratch count mismatch");
    return true;
}
}
