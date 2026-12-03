#pragma once
#include "lab_full_checkpoint.hpp"
#include "host_checkpoint_io.hpp"
#include <sys/file.h>

namespace genesis::storage::lab_full_checkpoint {
// Host-only adapter. The caller supplies a dedicated disposable experiment
// directory, never an Elecrow save directory. Hold one lock across read/step/save.
// This layer persists authoritative state, not observer CSV output or run metadata.
class HostCheckpoint {
    std::string directory_;
    Fd lock_;
    std::string path() const {return directory_+"/full-world.pglf";}
    std::string previous_path() const {return directory_+"/full-world.previous.pglf";}
    void publish_checked(const std::string& target,const Bytes& bytes) const {
        publish_file_at(directory_,target,bytes,limit);
        if(read_file(target,limit).bytes!=bytes)
            throw std::runtime_error("published full checkpoint readback differs");
    }
    static void require_context(const Snapshot& saved,std::uint64_t requested_seed,
                                std::uint64_t cadence) {
        if(!saved.state||!cadence||saved.state->founding.requested_seed!=requested_seed||
           saved.context.cadence!=cadence)
            throw std::runtime_error("full checkpoint experiment seed or cadence mismatch");
    }
public:
    explicit HostCheckpoint(std::string directory):
        directory_(std::move(directory)),
        lock_(::open(directory_.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW)) {
        if(lock_.value<0)throw io_error("open full-engine experiment directory");
        if(::flock(lock_.value,LOCK_EX|LOCK_NB)!=0)
            throw io_error("lock full-engine experiment directory");
    }
    std::unique_ptr<Snapshot> load(std::uint64_t requested_seed,std::uint64_t cadence) const {
        const auto stored=read_file(path(),limit);
        if(stored.missing)throw std::runtime_error("full checkpoint missing; explicit creation required");
        auto snapshot=decode(stored.bytes);
        require_context(*snapshot,requested_seed,cadence);
        return snapshot;
    }
    // Explicit recovery only: an older tick must never be presented as the
    // current state. Recover into a separate experiment; leave both files intact.
    std::unique_ptr<Snapshot> load_previous(std::uint64_t requested_seed,
                                            std::uint64_t cadence) const {
        const auto stored=read_file(previous_path(),limit);
        if(stored.missing)throw std::runtime_error("previous full checkpoint missing");
        auto snapshot=decode(stored.bytes);
        require_context(*snapshot,requested_seed,cadence);
        return snapshot;
    }
    void save(const integrated::State& state,bool allow_create=false) const {
        // Require a configured cadence; a zero-tick founding snapshot is not yet
        // a resumable experiment under this state-only checkpoint contract.
        if(!state.cadence)throw std::runtime_error("cannot save an unconfigured full-engine experiment");
        const auto bytes=encode(state);
        const auto prior=read_file(path(),limit);
        const auto backup=read_file(previous_path(),limit);
        if(prior.missing) {
            if(!backup.missing)
                throw std::runtime_error("primary checkpoint missing; previous recovery requires explicit action");
            if(!allow_create)throw std::runtime_error("refusing implicit full checkpoint creation");
        } else {
            // Corrupt, unsupported, or foreign existing state is never overwritten.
            const auto previous=decode(prior.bytes);
            require_context(*previous,state.founding.requested_seed,state.cadence);
            if(previous->context.seed!=state.world.seed||previous->context.tick>state.world.tick)
                throw std::runtime_error("full checkpoint world or tick conflict");
            // Check existing recovery evidence before any write. Equal ticks
            // are valid after interruption between backup and primary publication,
            // but only if the encoded state is identical.
            if(!backup.missing) {
                const auto older=decode(backup.bytes);
                require_context(*older,state.founding.requested_seed,state.cadence);
                if(older->context.seed!=previous->context.seed||
                   older->context.tick>previous->context.tick||
                   (older->context.tick==previous->context.tick&&backup.bytes!=prior.bytes))
                    throw std::runtime_error("previous full checkpoint conflicts with primary");
            }
            if(previous->context.tick==state.world.tick) {
                if(prior.bytes!=bytes)throw std::runtime_error("different full checkpoint state at same tick");
                return; // exact repeat is idempotent
            }
            // Preserve the last committed state before publishing its successor.
            // A crash here leaves the old primary and identical backup valid.
            if(backup.missing||backup.bytes!=prior.bytes)
                publish_checked(previous_path(),prior.bytes);
        }
        publish_checked(path(),bytes);
    }
};
}
