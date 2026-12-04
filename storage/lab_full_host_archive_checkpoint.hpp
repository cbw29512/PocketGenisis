#pragma once
#include "lab_full_archive_checkpoint.hpp"
#include "host_checkpoint_io.hpp"
#include <charconv>
#include <filesystem>
#include <optional>
#include <sys/file.h>

namespace genesis::storage::lab_full_archive_checkpoint {
struct Loaded {
    std::unique_ptr<Snapshot> snapshot;
    lab_full_history::DiskIndex history;
    std::optional<lab_full_history::Segment> pending;
};
class HostArchiveCheckpoint {
    std::string directory_;
    Fd lock_;
    std::string path() const{return directory_+"/full-world.pglf";}
    std::string previous_path() const{return directory_+"/full-world.previous.pglf";}
    void publish_checked(const std::string& target,const Bytes& bytes) const {
        publish_file_at(directory_,target,bytes,lab_full_checkpoint::limit);
        if(read_file(target,lab_full_checkpoint::limit).bytes!=bytes)
            throw std::runtime_error("published full archive checkpoint readback differs");
    }
    static void require_context(const Snapshot& saved,std::uint64_t requested_seed,
                                std::uint64_t cadence) {
        if(!saved.state||saved.history.requested_seed!=requested_seed||
           saved.state->founding.requested_seed!=requested_seed||saved.context.cadence!=cadence)
            throw std::runtime_error("full archive experiment seed or cadence mismatch");
    }
    static std::optional<std::uint64_t> segment_first(const std::string& name) {
        constexpr const char* prefix="lab-history-";
        constexpr const char* suffix=".pglh";
        if(name.rfind(prefix,0)!=0)return std::nullopt;
        const auto prefix_size=std::char_traits<char>::length(prefix);
        const auto suffix_size=std::char_traits<char>::length(suffix);
        if(name.size()<=prefix_size+suffix_size||
           name.compare(name.size()-suffix_size,suffix_size,suffix)!=0)
            throw std::runtime_error("malformed full-lab history filename");
        const auto first=name.data()+prefix_size;
        const auto last=name.data()+name.size()-suffix_size;
        std::uint64_t value{};const auto parsed=std::from_chars(first,last,value);
        if(parsed.ec!=std::errc{}||parsed.ptr!=last)
            throw std::runtime_error("invalid full-lab history segment ordinal");
        return value;
    }
    std::optional<lab_full_history::Segment> pending_segment(
            const Snapshot& snapshot,const lab_full_history::DiskIndex& history) const {
        const auto prefix=history.count();bool found=false;
        for(const auto& entry:std::filesystem::directory_iterator(directory_)) {
            const auto first=segment_first(entry.path().filename().string());
            if(!first||*first<prefix)continue;
            if(*first>prefix||found)
                throw std::runtime_error("unexpected future full-lab history segment");
            found=true;
        }
        if(!found)return std::nullopt;
        auto pending=lab_full_history::load_segment(directory_,snapshot.context.seed,
                                                     prefix,profile_identity());
        const auto& world=snapshot.state->world;
        if(pending.records.empty()||pending.records.size()>lab_full_history::segment_capacity||
           pending.records.size()>world.archive_count)
            throw std::runtime_error("pending full-lab retirement exceeds resident archive");
        lab_full_history::Segment expected{profile_identity(),world.seed,prefix,{}};
        expected.records.assign(world.archive.begin(),
            world.archive.begin()+static_cast<std::ptrdiff_t>(pending.records.size()));
        if(lab_full_history::encode(expected)!=lab_full_history::encode(pending))
            throw std::runtime_error("pending full-lab retirement differs from checkpoint tail");
        return pending;
    }
    bool header_matches(const Header& header,const integrated::State& state,
                        const lab_full_history::DiskIndex& history) const noexcept {
        return header.context.seed==state.world.seed&&header.context.cadence==state.cadence&&
            header.history.requested_seed==state.founding.requested_seed&&
            header.context.tick<=state.world.tick&&header.history.count<=history.count()&&
            header.history.next_id<=history.next_id()&&
            history.matches_prefix(header.history.count,header.history.fingerprint,
                                   header.history.causes);
    }
public:
    explicit HostArchiveCheckpoint(std::string directory):
        directory_(std::move(directory)),
        lock_(::open(directory_.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW)) {
        if(lock_.value<0)throw io_error("open full archive experiment directory");
        if(::flock(lock_.value,LOCK_EX|LOCK_NB)!=0)
            throw io_error("lock full archive experiment directory");
    }
    void publish_history_segment(const lab_full_history::Segment& segment) const {
        lab_full_history::publish_segment(directory_,segment);
    }
    Loaded load(std::uint64_t requested_seed,std::uint64_t cadence) const {
        const auto stored=read_file(path(),lab_full_checkpoint::limit);
        if(stored.missing)throw std::runtime_error("full archive checkpoint missing; explicit creation required");
        const auto header=inspect(stored.bytes);
        if(header.history.requested_seed!=requested_seed||header.context.cadence!=cadence)
            throw std::runtime_error("full archive checkpoint request mismatch");
        auto history=lab_full_history::DiskIndex::load(directory_,header.context.seed,
            header.history.count,header.history.next_id,profile_identity());
        auto snapshot=decode(stored.bytes,history);
        require_context(*snapshot,requested_seed,cadence);
        auto pending=pending_segment(*snapshot,history);
        return {std::move(snapshot),std::move(history),std::move(pending)};
    }
    // Explicit recovery only. The caller must decide whether to resume from
    // the older committed state; load() never silently falls back.
    Loaded load_previous(std::uint64_t requested_seed,std::uint64_t cadence) const {
        const auto stored=read_file(previous_path(),lab_full_checkpoint::limit);
        if(stored.missing)throw std::runtime_error("previous full archive checkpoint missing");
        const auto header=inspect(stored.bytes);
        if(header.history.requested_seed!=requested_seed||header.context.cadence!=cadence)
            throw std::runtime_error("previous full archive checkpoint request mismatch");
        auto history=lab_full_history::DiskIndex::load(directory_,header.context.seed,
            header.history.count,header.history.next_id,profile_identity());
        auto snapshot=decode(stored.bytes,history);
        require_context(*snapshot,requested_seed,cadence);
        auto pending=pending_segment(*snapshot,history);
        return {std::move(snapshot),std::move(history),std::move(pending)};
    }
    void save(const integrated::State& state,lab_full_history::DiskIndex& history,
              bool allow_create=false) const {
        const auto bytes=encode(state,history);
        const auto prior=read_file(path(),lab_full_checkpoint::limit);
        const auto backup=read_file(previous_path(),lab_full_checkpoint::limit);
        if(prior.missing) {
            if(!backup.missing)throw std::runtime_error("primary missing; explicit previous recovery required");
            if(!allow_create)throw std::runtime_error("refusing implicit full archive checkpoint creation");
        } else {
            const auto previous=inspect(prior.bytes);
            if(!header_matches(previous,state,history))
                throw std::runtime_error("existing full archive checkpoint conflicts with experiment");
            if(!backup.missing) {
                const auto older=inspect(backup.bytes);
                if(older.context.seed!=previous.context.seed||
                   older.context.cadence!=previous.context.cadence||
                   older.history.requested_seed!=previous.history.requested_seed||
                   older.context.tick>previous.context.tick||
                   older.history.count>previous.history.count||
                   !history.matches_prefix(older.history.count,older.history.fingerprint,older.history.causes)||
                   (older.context.tick==previous.context.tick&&backup.bytes!=prior.bytes))
                    throw std::runtime_error("previous full archive checkpoint conflicts with primary");
            }
            if(previous.context.tick==state.world.tick) {
                if(prior.bytes!=bytes)throw std::runtime_error("different full archive state at same tick");
                return;
            }
            if(backup.missing||backup.bytes!=prior.bytes)publish_checked(previous_path(),prior.bytes);
        }
        publish_checked(path(),bytes);
    }
};
}
