#pragma once
#include "checkpoint.hpp"
#include "host_checkpoint_io.hpp"
namespace genesis::storage {
inline Recovery load_host(const std::string& directory) {
    try {
        const auto a=read_file(slot_path(directory,0)),b=read_file(slot_path(directory,1));
        return recover(a.bytes,b.bytes);
    } catch(const std::exception& e) {Recovery r{};r.state.error=e.what();return r;}
}
struct SaveResult {std::uint64_t generation{};std::string error;};
inline SaveResult save_host(const std::string& directory,const World& w,bool allow_create=false) {
    try {
        const auto a=read_file(slot_path(directory,0)),b=read_file(slot_path(directory,1));
        auto prior=recover(a.bytes,b.bytes);
        std::uint64_t generation=1;int slot=0;
        if(prior.state.world) {
            if(prior.state.world->seed!=w.seed||prior.state.world->tick>w.tick)
                throw std::runtime_error("world seed or time conflict");
            if(prior.state.world->tick==w.tick&&encode(*prior.state.world,1)!=encode(w,1))
                throw std::runtime_error("different state at the same tick");
            if(prior.state.generation==std::numeric_limits<std::uint64_t>::max())
                throw std::runtime_error("checkpoint generation exhausted");
            generation=prior.state.generation+1;slot=1-prior.slot;
        } else if(!allow_create||!a.missing||!b.missing) {
            throw std::runtime_error("refusing to overwrite missing, corrupt or conflicting checkpoints: "+prior.state.error);
        }
        publish_file(directory,slot,encode(w,generation));
        return {generation,{}};
    } catch(const std::exception& e) {return {0,e.what()};}
}
} // namespace genesis::storage
