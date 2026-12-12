#pragma once
#include "lab_full_history_space.hpp"
#include "lab_full_history_host_io.hpp"
#include "lab_full_history_index_core.hpp"
#include <memory>

namespace genesis::storage::lab_full_history {
class HostHistoryBackend {
    std::unique_ptr<Fd> fd_,prefix_fd_;
    std::string directory_;
public:
    // Implicit construction retains the original DiskIndex::load(path,...) API.
    HostHistoryBackend(const std::string& directory):directory_(directory){}
    void initialize(std::uint64_t next_id){
        require_scratch_space(directory_,next_id);
        std::string temporary=directory_+"/.lab-history-index-XXXXXX";
        fd_=std::make_unique<Fd>(-1);
        fd_->value=::mkstemp(temporary.data());
        if(fd_->value<0)throw io_error("create full-lab history scratch index");
        if(::unlink(temporary.c_str())!=0)throw io_error("unlink full-lab history scratch index");
        if(::ftruncate(fd_->value,static_cast<off_t>(scratch_bytes(next_id)))!=0)
            throw io_error("size full-lab history scratch index");
        std::string prefix_path=directory_+"/.lab-history-prefix-XXXXXX";
        prefix_fd_=std::make_unique<Fd>(-1);
        prefix_fd_->value=::mkstemp(prefix_path.data());
        if(prefix_fd_->value<0)throw io_error("create full-lab prefix scratch index");
        if(::unlink(prefix_path.c_str())!=0)throw io_error("unlink full-lab prefix scratch index");
    }
    void extend(std::uint64_t next_id){
        require_scratch_space(directory_,next_id);
        if(::ftruncate(fd_->value,static_cast<off_t>(scratch_bytes(next_id)))!=0)
            throw io_error("extend full-lab history scratch index");
    }
    Segment load_segment(std::uint64_t seed,std::uint64_t first,std::uint64_t profile) const {
        return lab_full_history::load_segment(directory_,seed,first,profile);
    }
    void admit_segment(const Segment&) const noexcept {}
    bool read_row(std::uint64_t id,DeathRecord& row) const{return read_disk_row(fd_->value,id,row);}
    void write_row(const DeathRecord& row){write_disk_row(fd_->value,row);}
    bool read_prefix(std::uint64_t count,std::uint64_t hash,const PrefixCauses& causes) const{
        return lab_full_history::read_prefix(prefix_fd_->value,count,hash,causes);
    }
    void write_prefix(std::uint64_t count,std::uint64_t hash,const PrefixCauses& causes){
        lab_full_history::write_prefix(prefix_fd_->value,count,hash,causes);
    }
};
using DiskIndex=BasicDiskIndex<HostHistoryBackend>;
}
