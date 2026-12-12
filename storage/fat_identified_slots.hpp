#pragma once
#include "identified_slots.hpp"
#include "identity_manifest.hpp"
#include "fat_file_io.hpp"
namespace genesis::storage::identified_checkpoint {
// Disposable PGID slot adapter; preserve its existing paths and limits.
class FatSlots {
    std::string dir_;
    FatFiles files_;
    std::string path(int slot) const {
        if(slot!=0&&slot!=1)throw std::runtime_error("invalid slot");
        return dir_+(slot==0?"/world-a.pgid":"/world-b.pgid");
    }
public:
    explicit FatSlots(std::string directory):dir_(std::move(directory)),files_(dir_){}
    SlotRead read(int slot) const {
        auto r=files_.read_path(path(slot),limit);return {std::move(r.bytes),r.missing};
    }
    void publish(int slot,const Bytes& bytes){
        if(bytes.empty()||bytes.size()>limit)throw std::runtime_error("invalid checkpoint size");
        files_.write_path(path(slot),bytes,O_TRUNC);
    }
    SlotRead manifest() const {
        auto r=files_.read_path(dir_+"/identity.pgim",identity_manifest::size);
        return {std::move(r.bytes),r.missing};
    }
    void create_manifest(const world_identity::Identity& id){
        if(!manifest().missing||!read(0).missing||!read(1).missing)
            throw std::runtime_error("world directory already contains identity or checkpoints");
        const auto bytes=identity_manifest::encode(id);
        files_.write_path(dir_+"/identity.pgim",bytes,O_EXCL);
        const auto checked=manifest();
        if(checked.missing||checked.bytes!=bytes)throw std::runtime_error("identity readback mismatch");
    }
};
}
