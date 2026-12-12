#pragma once
#include "lab_full_archive_checkpoint.hpp"
#include "lab_full_history_index.hpp"
#include "host_checkpoint_io.hpp"
#include "lab_full_archive_host_segments.hpp"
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
    bool header_matches(const Header& header,const integrated::State& state,
                        const lab_full_history::DiskIndex& history) const noexcept {
        return header.context.seed==state.world.seed&&header.context.cadence==state.cadence&&
            header.history.requested_seed==state.founding.requested_seed&&
            header.context.tick<=state.world.tick&&header.history.count<=history.count()&&
            header.history.next_id<=history.next_id()&&
            history.matches_prefix(header.history.count,header.history.fingerprint,
                                   header.history.causes);
    }
    static bool same_tick_retirement(const Header& before,const Header& after,
                                     const lab_full_history::DiskIndex& history) noexcept {
        if(before.context.seed!=after.context.seed||
           before.context.tick!=after.context.tick||
           before.context.cadence!=after.context.cadence||
           before.history.requested_seed!=after.history.requested_seed||
           before.history.next_id!=after.history.next_id||
           before.history.descendants!=after.history.descendants||
           before.history.archive<after.history.archive||
           before.history.count>after.history.count||
           // A previously committed retirement is still valid after new
           // births/creations extend the current index. Its own before/after
           // cursors must agree, and both prefixes must remain verified.
           after.history.next_id>history.next_id())return false;
        const auto retired=std::uint64_t(before.history.archive-after.history.archive);
        if(!retired||after.history.count-before.history.count!=retired||
           !history.matches_prefix(before.history.count,before.history.fingerprint,
                                   before.history.causes)||
           !history.matches_prefix(after.history.count,after.history.fingerprint,
                                   after.history.causes))return false;
        std::uint64_t cause_delta=0;
        for(std::size_t i=0;i<after.history.causes.size();++i) {
            if(after.history.causes[i]<before.history.causes[i])return false;
            const auto delta=after.history.causes[i]-before.history.causes[i];
            if(delta>std::numeric_limits<std::uint64_t>::max()-cause_delta)return false;
            cause_delta+=delta;
        }
        return cause_delta==retired;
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
        auto pending=lab_full_archive_checkpoint::pending_segment(directory_,*snapshot,history);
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
        auto pending=lab_full_archive_checkpoint::pending_segment(directory_,*snapshot,history);
        return {std::move(snapshot),std::move(history),std::move(pending)};
    }
    void save(const integrated::State& state,lab_full_history::DiskIndex& history,
              bool allow_create=false) const {
        const auto bytes=encode(state,history);
        const auto current=inspect(bytes);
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
                   older.history.next_id>previous.history.next_id||
                   !history.matches_prefix(older.history.count,older.history.fingerprint,older.history.causes)||
                   (older.context.tick==previous.context.tick&&backup.bytes!=prior.bytes&&
                    !same_tick_retirement(older,previous,history)))
                    throw std::runtime_error("previous full archive checkpoint conflicts with primary");
            }
            if(previous.context.tick==state.world.tick) {
                if(prior.bytes==bytes)return;
                if(!same_tick_retirement(previous,current,history))
                    throw std::runtime_error("same-tick checkpoint change is not a history retirement");
            }
            if(backup.missing||backup.bytes!=prior.bytes)publish_checked(previous_path(),prior.bytes);
        }
        publish_checked(path(),bytes);
    }
};
}
