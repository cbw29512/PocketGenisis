#include "observer_checkpoint_history.hpp"
#include "../storage/fat_identified_slots.hpp"
#include "../storage/history_index.hpp"
#include <iostream>

// Operate on an offline verified copy of a device's identity and two slots.
// Compile with that exact checkpoint profile; never open an active SD writer.
// The existing decoder refuses unsupported/experimental official formats.
int main(int argc,char** argv){
    try{
        if(argc!=3)throw std::runtime_error("usage: observer-checkpoint-history COPIED_DIRECTORY EXPECTED_UUID_HEX");
        namespace c=genesis::storage::identified_checkpoint;
        namespace m=genesis::storage::identity_manifest;
        namespace p=genesis::observer::checkpoint_history;
        c::FatSlots slots(argv[1]);
        const auto manifest=slots.manifest();
        const auto identity=m::decode(manifest.bytes);
        if(manifest.missing||!identity.valid||p::uuid_text(identity.identity)!=argv[2])
            throw std::runtime_error("independent world identity mismatch");
        auto recovered=c::load(slots,identity.identity);
        const auto& selected=recovered.checkpoint;
        if(!selected.state.simulation||selected.migration_required)
            throw std::runtime_error("checkpoint recovery refused: "+selected.state.error);
        // A torn newer slot may be a rollback; don't publish the fallback.
        if(selected.degraded&&selected.state.generation!=1)
            throw std::runtime_error("degraded checkpoint requires explicit recovery");
        if(selected.degraded){
            const auto other=slots.read(1-selected.slot);
            if(!other.missing)throw std::runtime_error("degraded checkpoint requires explicit recovery");
        }
        const auto& state=selected.state.simulation->state();
        const auto empty=genesis::storage::HistoryIndex::load(argv[1],state.world.seed,0);
        p::write(std::cout,state,identity.identity,selected.state.generation,
                 selected.state.source_rules,empty);
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"checkpoint history rejected: "<<e.what()<<'\n';return 1;
    }
}
