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
    void save(const integrated::State& state,bool allow_create=false) const {
        // Require a configured cadence; a zero-tick founding snapshot is not yet
        // a resumable experiment under this state-only checkpoint contract.
        if(!state.cadence)throw std::runtime_error("cannot save an unconfigured full-engine experiment");
        const auto bytes=encode(state);
        const auto prior=read_file(path(),limit);
        if(prior.missing) {
            if(!allow_create)throw std::runtime_error("refusing implicit full checkpoint creation");
        } else {
            // Corrupt, unsupported, or foreign existing state is never overwritten.
            const auto previous=decode(prior.bytes);
            require_context(*previous,state.founding.requested_seed,state.cadence);
            if(previous->context.seed!=state.world.seed||previous->context.tick>state.world.tick)
                throw std::runtime_error("full checkpoint world or tick conflict");
            if(previous->context.tick==state.world.tick) {
                if(prior.bytes!=bytes)throw std::runtime_error("different full checkpoint state at same tick");
                return; // exact repeat is idempotent
            }
        }
        // Shared checked write: temp, fsync, exact readback, rename, directory fsync.
        publish_file_at(directory_,path(),bytes,limit);
        if(read_file(path(),limit).bytes!=bytes)
            throw std::runtime_error("published full checkpoint readback differs");
    }
};
}
