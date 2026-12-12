#pragma once
#include "lab_full_fat_slots.hpp"
#include "lab_full_history_index_core.hpp"
#include "lab_full_history_row_codec.hpp"
#include "posix_io.hpp"
#include <functional>
#include <optional>
#include <dirent.h>

namespace genesis::storage::lab_full_device {
namespace history=lab_full_history;
// FAT's VFS is not a POSIX sparse-file or hard-link filesystem. Scratch
// files are derived, allocated explicitly, and never replace committed
// immutable segments. A crashed process may leave named scratch files.
class ScratchFile {
    std::string path_;
    int fd_{-1};
    std::uint64_t size_{};
    void seek(std::uint64_t offset) const {
        if(offset>static_cast<std::uint64_t>(std::numeric_limits<off_t>::max())||
           ::lseek(fd_,static_cast<off_t>(offset),SEEK_SET)!=static_cast<off_t>(offset))
            throw io_error("seek full device scratch");
    }
    void write_all(const std::uint8_t* data,std::size_t size){
        std::size_t done=0;
        while(done<size){
            const auto n=::write(fd_,data+done,size-done);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw io_error("write full device scratch");
            done+=static_cast<std::size_t>(n);
        }
    }
public:
    ScratchFile(const std::string& directory,const char* kind){
        // Exclusive named scratch avoids unlinking open files on FAT or
        // overwriting another open index. Bounded stale-file exhaustion is
        // explicit recovery, not a reason to erase existing files.
        for(unsigned attempt=0;attempt<64;++attempt){
            path_=directory+"/.pgfd-"+kind+"-"+std::to_string(attempt);
            fd_=::open(path_.c_str(),O_RDWR|O_CREAT|O_EXCL,0600);
            if(fd_>=0)return;
            if(errno!=EEXIST)throw io_error("create full device scratch");
        }
        throw std::runtime_error("full device scratch cleanup required");
    }
    ScratchFile(const ScratchFile&)=delete;
    ScratchFile& operator=(const ScratchFile&)=delete;
    ~ScratchFile(){if(fd_>=0){::close(fd_);::unlink(path_.c_str());}}
    std::uint64_t size() const noexcept{return size_;}
    void extend(std::uint64_t target){
        if(target<size_||target>static_cast<std::uint64_t>(std::numeric_limits<off_t>::max()))
            throw std::runtime_error("full device scratch bound invalid");
        seek(size_);
        const std::array<std::uint8_t,4096> zeros{};
        while(size_<target){
            const auto n=static_cast<std::size_t>(std::min<std::uint64_t>(zeros.size(),target-size_));
            write_all(zeros.data(),n);size_+=n;
        }
    }
    Bytes read(std::uint64_t offset,std::size_t size) const {
        if(offset>size_||size>size_-offset)throw std::runtime_error("full device scratch read exceeds extent");
        seek(offset);Bytes bytes(size);std::size_t done=0;
        while(done<size){
            const auto n=::read(fd_,bytes.data()+done,size-done);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw io_error("read full device scratch");
            done+=static_cast<std::size_t>(n);
        }
        return bytes;
    }
    void write(std::uint64_t offset,const Bytes& bytes){
        if(offset>size_||bytes.size()>size_-offset)throw std::runtime_error("full device scratch write exceeds extent");
        seek(offset);write_all(bytes.data(),bytes.size());
    }
};
class FatHistoryFiles {
    std::string directory_;
    world_identity::Identity id_;
    FatSlots slots_;
    FatFiles files_;
    std::string path(std::uint64_t first) const{
        return directory_+"/lab-history-"+std::to_string(first)+".pglh";
    }
public:
    FatHistoryFiles(std::string directory,const world_identity::Identity& id):
        directory_(std::move(directory)),id_(id),slots_(directory_),files_(directory_){}
    bool bound(const std::string& directory,const world_identity::Identity& id) const noexcept{
        return directory_==directory&&world_identity::equal(id_,id);
    }
    void require_identity() const{slots_.require_identity(id_);}
    history::Segment load(std::uint64_t seed,std::uint64_t first,std::uint64_t profile) const{
        require_identity();const auto stored=files_.read_path(path(first),history::segment_limit);
        if(stored.missing)throw std::runtime_error("missing committed full device history segment");
        auto segment=history::decode(stored.bytes,profile);
        if(segment.seed!=seed||segment.first!=first)
            throw std::runtime_error("full device segment identity conflict");
        require_identity();return segment;
    }
    void publish(const history::Segment& segment){
        require_identity();const auto bytes=history::encode(segment);const auto target=path(segment.first);
        const auto existing=files_.read_path(target,history::segment_limit);
        if(!existing.missing){
            if(existing.bytes!=bytes)throw std::runtime_error("immutable full device history conflict");
            // Never overwrite a partial/existing segment during automatic recovery.
            require_identity();return;
        }
        files_.write_path(target,bytes,O_EXCL);
        if(!files_.verify_path(target,bytes))throw std::runtime_error("full device history readback differs");
        require_identity();
    }
    // Only one future segment at the committed cursor can be the interrupted
    // retirement. Validate contents against the actual resident prefix;
    // no later files or directory-derived commitment are accepted.
    std::optional<history::Segment> pending(const archive::Snapshot& snapshot) const{
        require_identity();
        const auto first=snapshot.history.count;
        struct Dir {
            DIR* value;~Dir(){if(value)::closedir(value);}
            void finish(){auto* d=value;value=nullptr;if(::closedir(d)!=0)throw io_error("close full device archive");}
        } dir{::opendir(directory_.c_str())};
        if(!dir.value)throw io_error("open full device archive");
        bool found=false;
        for(;;){
            errno=0;const auto* entry=::readdir(dir.value);
            if(!entry){if(errno)throw io_error("read full device archive");break;}
            const std::string name=entry->d_name;
            const std::string prefix="lab-history-",suffix=".pglh";
            if(name.rfind(prefix,0)!=0)continue;
            if(name.size()<=prefix.size()+suffix.size()||
               name.compare(name.size()-suffix.size(),suffix.size(),suffix)!=0)
                throw std::runtime_error("malformed full device history filename");
            std::uint64_t value=0;
            const auto end=name.size()-suffix.size();
            for(std::size_t i=prefix.size();i<end;++i){
                const auto c=name[i];
                if(c<'0'||c>'9'||value>(UINT64_MAX-unsigned(c-'0'))/10)
                    throw std::runtime_error("invalid full device archive ordinal");
                value=value*10+unsigned(c-'0');
            }
            if(name!=prefix+std::to_string(value)+suffix)
                throw std::runtime_error("noncanonical full device archive filename");
            if(value<first)continue;
            if(value!=first||found)throw std::runtime_error("unexpected future full device segment");
            found=true;
        }
        dir.finish();
        if(!found){require_identity();return std::nullopt;}
        if(!snapshot.state)throw std::runtime_error("missing full device snapshot");
        auto segment=load(snapshot.context.seed,first,archive::profile_identity());
        const auto& world=snapshot.state->world;
        if(segment.records.size()>world.archive_count)
            throw std::runtime_error("pending full device retirement exceeds resident archive");
        history::Segment expected{archive::profile_identity(),world.seed,first,{}};
        expected.records.assign(world.archive.begin(),
            world.archive.begin()+static_cast<std::ptrdiff_t>(segment.records.size()));
        if(history::encode(expected)!=history::encode(segment))
            throw std::runtime_error("pending full device retirement differs from actual resident prefix");
        return segment;
    }
};
// Same index logic and exact row encoding as the host; only the random
// access, file allocation and segment publication differ on FAT.
class FatHistoryBackend {
    std::string directory_;
    FatHistoryFiles files_;
    std::function<std::uint64_t()> available_;
    std::unique_ptr<ScratchFile> records_,prefixes_;
    void require_space(std::uint64_t bytes) const{
        files_.require_identity();
        if(!available_||available_()<bytes)throw std::runtime_error("insufficient full device scratch space");
    }
    void grow(ScratchFile& file,std::uint64_t size){
        if(size<=file.size())return;
        require_space(size-file.size());file.extend(size);
    }
public:
    FatHistoryBackend(std::string directory,const world_identity::Identity& id,
                      std::function<std::uint64_t()> available):
        directory_(std::move(directory)),files_(directory_,id),available_(std::move(available)){}
    bool bound(const std::string& directory,const world_identity::Identity& id) const noexcept{return files_.bound(directory,id);}
    void initialize(std::uint64_t next_id){
        const auto bytes=history::scratch_bytes(next_id);
        if(bytes>UINT64_MAX-history::prefix_row_bytes)throw std::runtime_error("device scratch budget overflow");
        require_space(bytes+history::prefix_row_bytes);
        records_=std::make_unique<ScratchFile>(directory_,"ids");
        prefixes_=std::make_unique<ScratchFile>(directory_,"prefix");
        grow(*records_,bytes);grow(*prefixes_,history::prefix_row_bytes);
    }
    void extend(std::uint64_t next_id){grow(*records_,history::scratch_bytes(next_id));}
    history::Segment load_segment(std::uint64_t seed,std::uint64_t first,std::uint64_t profile) const{
        return files_.load(seed,first,profile);
    }
    void admit_segment(const history::Segment& segment) const {
        const auto committed=files_.load(segment.seed,segment.first,segment.profile_identity);
        if(history::encode(committed)!=history::encode(segment))
            throw std::runtime_error("full device archive append lacks exact durable segment");
    }
    bool read_row(std::uint64_t id,DeathRecord& row) const {
        return history::decode_disk_row(records_->read(history::disk_row_offset(id),history::disk_row_size()),id,row);
    }
    void write_row(const DeathRecord& row){records_->write(history::disk_row_offset(row.citizen.id),history::disk_row(row));}
    bool read_prefix(std::uint64_t count,std::uint64_t hash,const history::PrefixCauses& causes) const{
        const auto offset=static_cast<std::uint64_t>(history::prefix_offset(count));
        if(offset>prefixes_->size()||history::prefix_row_bytes>prefixes_->size()-offset)return false;
        return history::valid_prefix_bytes(prefixes_->read(offset,history::prefix_row_bytes),count,hash,causes);
    }
    void write_prefix(std::uint64_t count,std::uint64_t hash,const history::PrefixCauses& causes){
        const auto offset=static_cast<std::uint64_t>(history::prefix_offset(count));
        grow(*prefixes_,offset+history::prefix_row_bytes);
        prefixes_->write(offset,history::prefix_bytes(count,hash,causes));
    }
};
using FatHistoryIndex=history::BasicDiskIndex<FatHistoryBackend>;
struct ArchiveLoaded {
    std::unique_ptr<archive::Snapshot> snapshot;
    FatHistoryIndex history;
    std::optional<history::Segment> pending;
    std::uint64_t generation{};
    int slot{-1};
    bool degraded{};
};
class DeviceArchiveCheckpoint {
    std::string directory_;
    world_identity::Identity id_;
    FatSlots slots_;
    FatHistoryFiles segments_;
    std::function<std::uint64_t()> available_;
public:
    DeviceArchiveCheckpoint(std::string directory,const world_identity::Identity& id,
                            std::function<std::uint64_t()> available):
        directory_(std::move(directory)),id_(id),slots_(directory_),segments_(directory_,id),
        available_(std::move(available)){}
    void create_manifest(){slots_.create_manifest(id_);}
    FatHistoryIndex history_index(std::uint64_t seed,std::uint64_t count,std::uint64_t next_id) const{
        return FatHistoryIndex::load(FatHistoryBackend(directory_,id_,available_),seed,count,next_id,
                                     archive::profile_identity());
    }
    ArchiveLoaded load(std::uint64_t requested_seed,std::uint64_t cadence){
        auto selected=lab_full_device::load(slots_,id_,requested_seed,cadence,[&](const archive::Header& h){
            return history_index(h.context.seed,h.history.count,h.history.next_id);
        });
        auto pending=segments_.pending(*selected.snapshot);
        return {std::move(selected.snapshot),std::move(selected.history),std::move(pending),
                selected.generation,selected.slot,selected.degraded};
    }
    Saved save(const integrated::State& state,FatHistoryIndex& index,bool create=false){
        if(!index.backend().bound(directory_,id_))throw std::runtime_error("full device index directory or identity conflict");
        return lab_full_device::save(slots_,id_,state,index,create);
    }
    void publish_history_segment(const history::Segment& segment){
        const auto current=scan(slots_,id_).newest;
        if(!current.valid||segment.seed!=current.header.context.seed||
           segment.profile_identity!=archive::profile_identity()||
           segment.first!=current.header.history.count||
           segment.records.size()>current.header.history.archive)
            throw std::runtime_error("full device segment does not follow committed resident checkpoint");
        segments_.publish(segment);
    }
};
}
