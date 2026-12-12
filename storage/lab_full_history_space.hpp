#pragma once
#include "lab_full_history_prefix_rows.hpp"
#include <sys/statvfs.h>

namespace genesis::storage::lab_full_history {
inline void require_scratch_space(const std::string& directory,std::uint64_t next_id) {
    struct statvfs space{};
    if(::statvfs(directory.c_str(),&space)!=0)throw io_error("query full-lab history storage");
    if(!space.f_frsize)throw std::runtime_error("unknown full-lab history allocation unit");
    const auto block=static_cast<std::uint64_t>(space.f_frsize);
    const auto available=static_cast<std::uint64_t>(space.f_bavail);
    if(block&&available>std::numeric_limits<std::uint64_t>::max()/block)
        throw std::runtime_error("full-lab history free-space value overflow");
    const auto free_bytes=available*block;
    const auto records=scratch_bytes(next_id);
    // One prefix slot per possible death plus the zero prefix is a
    // conservative upper bound, even when the actual file is sparse.
    const auto prefixes=static_cast<std::uint64_t>(prefix_offset(next_id-3))+prefix_row_bytes;
    if(prefixes>UINT64_MAX-records)throw std::runtime_error("full-lab scratch budget overflow");
    const auto needed=records+prefixes;
    if(needed>std::numeric_limits<std::uint64_t>::max()-block||free_bytes<needed+block)
        throw std::runtime_error("insufficient storage for full-lab history validation");
}
}
