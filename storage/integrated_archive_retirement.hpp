#pragma once
#include "integrated_archive_checkpoint.hpp"

namespace genesis::storage::integrated_archive {
inline Bytes record_bytes(const DeathRecord& d){
    Writer out;citizen_fields<true>(out,d.citizen);out.field(d.death_tick);out.field(d.cause);
    return std::move(out.bytes);
}
// The adapter must publish and read back immutable segments before calling.
// This operation prepares the replacement checkpoint, never edits the source
// state or releases its memory. The adapter commits only to the inactive slot.
template<class OldIndex,class NewIndex>
inline Bytes prepare_retirement(const world_identity::Identity& id,
    const integrated::State& source,const integrated::Observation& observation,
    const OldIndex& old_history,const NewIndex& new_history,
    std::uint64_t generation,std::size_t count){
    if(!count||count>source.world.archive_count||
       old_history.count()>std::numeric_limits<std::uint64_t>::max()-count||
       new_history.count()!=old_history.count()+count||
       generation==std::numeric_limits<std::uint64_t>::max())
        throw std::runtime_error("invalid retirement count or generation");
    // Refuse any alteration of already archived identities, even if the
    // replacement index has the correct seed and total count.
    if(!old_history.visit([&](const DeathRecord& d){
        const auto* actual=new_history.find(d.citizen.id);
        return actual&&record_bytes(*actual)==record_bytes(d);
    }))throw std::runtime_error("prior archive record changed");
    for(std::size_t i=0;i<count;++i){
        const auto& d=source.world.archive[i];
        const auto* actual=new_history.find(d.citizen.id);
        if(!actual||record_bytes(*actual)!=record_bytes(d))
            throw std::runtime_error("retirement readback mismatch");
    }
    // Both full views are verified by the same authoritative codec.
    (void)encode(id,source,observation,old_history,generation);
    auto candidate=std::make_unique<integrated::State>(source);
    auto& w=candidate->world;
    for(std::size_t i=count;i<w.archive_count;++i)w.archive[i-count]=w.archive[i];
    for(std::size_t i=w.archive_count-count;i<w.archive_count;++i)w.archive[i]=DeathRecord{};
    w.archive_count-=count;
    return encode(id,*candidate,observation,new_history,generation+1);
}
}
