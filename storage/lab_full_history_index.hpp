#pragma once
#include "lab_full_history_space.hpp"
#include "lab_full_history_host_io.hpp"
#include <array>
#include <memory>
#include <vector>

namespace genesis::storage::lab_full_history {
inline std::uint64_t scratch_bytes(std::uint64_t next_id) {
    if(next_id<3)throw std::runtime_error("invalid full-lab history identity bound");
    const auto rows=next_id-3,size=static_cast<std::uint64_t>(disk_row_size());
    const auto maximum=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
    if(rows&&size>maximum/rows)throw std::runtime_error("full-lab history scratch offset exhausted");
    return rows*size;
}
inline void require_scratch_space(const std::string& directory,std::uint64_t next_id) {
    struct statvfs space{};
    if(::statvfs(directory.c_str(),&space)!=0)throw io_error("query full-lab history storage");
    if(!space.f_frsize)throw std::runtime_error("unknown full-lab history allocation unit");
    const auto block=static_cast<std::uint64_t>(space.f_frsize);
    const auto available=static_cast<std::uint64_t>(space.f_bavail);
    if(block&&available>std::numeric_limits<std::uint64_t>::max()/block)
        throw std::runtime_error("full-lab history free-space value overflow");
    const auto free_bytes=available*block,needed=scratch_bytes(next_id);
    if(needed>std::numeric_limits<std::uint64_t>::max()-block||free_bytes<needed+block)
        throw std::runtime_error("insufficient storage for full-lab history validation");
}

class DiskIndex {
    struct PrefixState {
        std::uint64_t count{},fingerprint{};
        std::array<std::uint64_t,6> causes{};
    };
    std::unique_ptr<Fd> fd_;
    std::string directory_;
    std::uint64_t seed_{},count_{},next_id_{},profile_identity_{};
    std::uint64_t fingerprint_{UINT64_C(14695981039346656037)};
    DeathRecord last_{};
    mutable DeathRecord lookup_{};
    std::array<std::uint64_t,6> causes_{};
    std::vector<PrefixState> prefixes_;
    DiskIndex()=default;

    void hash_record(const DeathRecord& death) {
        Writer row;
        lab_biology::citizen_fields(row,death.citizen);
        row.field(death.death_tick);row.field(death.cause);
        for(const auto byte:row.bytes) {
            fingerprint_^=byte;
            fingerprint_*=UINT64_C(1099511628211);
        }
    }
    void save_prefix_state() {
        prefixes_.push_back({count_,fingerprint_,causes_});
    }
public:
    DiskIndex(const DiskIndex&)=delete;
    DiskIndex& operator=(const DiskIndex&)=delete;
    DiskIndex(DiskIndex&&)=default;
    DiskIndex& operator=(DiskIndex&&)=default;

    static DiskIndex load(const std::string& directory,std::uint64_t seed,
                          std::uint64_t prefix,std::uint64_t next_id,
                          std::uint64_t profile_identity) {
        if(!profile_identity||next_id<3||prefix>next_id-3||
           next_id-3-prefix>history_capacity)
            throw std::runtime_error("invalid full-lab history prefix bounds");
        require_scratch_space(directory,next_id);
        DiskIndex index;
        index.directory_=directory;index.seed_=seed;index.next_id_=next_id;index.profile_identity_=profile_identity;
        std::string temporary=directory+"/.lab-history-index-XXXXXX";
        index.fd_=std::make_unique<Fd>(-1);
        index.fd_->value=::mkstemp(temporary.data());
        if(index.fd_->value<0)throw io_error("create full-lab history scratch index");
        if(::unlink(temporary.c_str())!=0)throw io_error("unlink full-lab history scratch index");
        if(::ftruncate(index.fd_->value,static_cast<off_t>(scratch_bytes(next_id)))!=0)
            throw io_error("size full-lab history scratch index");
        index.save_prefix_state();
        while(index.count_<prefix) {
            auto segment=load_segment(directory,seed,index.count_,profile_identity);
            if(segment.records.size()>prefix-index.count_)
                throw std::runtime_error("full-lab history crosses committed prefix");
            index.append(segment);
        }
        if(index.count_!=prefix)throw std::runtime_error("incomplete full-lab history prefix");
        return index;
    }

    void extend(std::uint64_t next_id) {
        if(next_id<next_id_||next_id<3)
            throw std::runtime_error("full-lab history identity bound moved backwards");
        if(next_id==next_id_)return;
        require_scratch_space(directory_,next_id);
        const auto bytes=scratch_bytes(next_id);
        if(::ftruncate(fd_->value,static_cast<off_t>(bytes))!=0)
            throw io_error("extend full-lab history scratch index");
        next_id_=next_id;
    }

    void append(const Segment& segment) {
        if(segment.seed!=seed_||segment.profile_identity!=profile_identity_||
           segment.first!=count_||!valid_segment(segment))
            throw std::runtime_error("foreign or non-contiguous full-lab history append");
        auto previous=last_;
        for(const auto& death:segment.records) {
            if(death.citizen.id>=next_id_||
               (count_&&(death.death_tick<previous.death_tick||
                (death.death_tick==previous.death_tick&&death.citizen.id<=previous.citizen.id))))
                throw std::runtime_error("full-lab history chronology or identity conflict");
            DeathRecord duplicate{};
            if(read_disk_row(fd_->value,death.citizen.id,duplicate))
                throw std::runtime_error("duplicate full-lab historical identity");
            previous=death;
        }
        for(const auto& death:segment.records)write_disk_row(fd_->value,death);
        for(const auto& death:segment.records) {
            const auto cause=static_cast<unsigned>(death.cause);
            if(cause<1||cause>causes_.size()||
               causes_[cause-1]==std::numeric_limits<std::uint64_t>::max()||
               count_==std::numeric_limits<std::uint64_t>::max())
                throw std::runtime_error("full-lab history counter overflow");
            hash_record(death);
            ++causes_[cause-1];
            last_=death;++count_;
        }
        save_prefix_state();
    }

    bool matches_prefix(std::uint64_t count,std::uint64_t fingerprint,
                        const std::array<std::uint64_t,6>& causes) const noexcept {
        const auto found=std::lower_bound(prefixes_.begin(),prefixes_.end(),count,
            [](const PrefixState& row,std::uint64_t key){return row.count<key;});
        return found!=prefixes_.end()&&found->count==count&&
            found->fingerprint==fingerprint&&found->causes==causes;
    }
    std::uint64_t seed() const noexcept{return seed_;}
    std::uint64_t count() const noexcept{return count_;}
    std::uint64_t next_id() const noexcept{return next_id_;}
    std::uint64_t profile_identity() const noexcept{return profile_identity_;}
    std::uint64_t fingerprint() const noexcept{return fingerprint_;}
    const std::array<std::uint64_t,6>& causes() const noexcept{return causes_;}
    const DeathRecord* last() const noexcept{return count_?&last_:nullptr;}

    const DeathRecord* find(std::uint64_t id) const {
        if(id<3||id>=next_id_)return nullptr;
        return read_disk_row(fd_->value,id,lookup_)?&lookup_:nullptr;
    }
    template<class Visit> bool visit(const Visit& visitor) const {
        std::uint64_t visited=0;
        for(std::uint64_t id=3;id<next_id_;++id) {
            DeathRecord row{};
            if(!read_disk_row(fd_->value,id,row))continue;
            ++visited;
            if(!visitor(row))return false;
        }
        if(visited!=count_)throw std::runtime_error("full-lab history scratch count mismatch");
        return true;
    }
};
}
