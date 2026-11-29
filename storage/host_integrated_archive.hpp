#pragma once
#include "integrated_archive_retirement.hpp"
#include "disk_history_index.hpp"
#include "host_identified_slots.hpp"
#include <filesystem>

namespace genesis::storage::integrated_archive {
// POSIX reference only. An exclusive single writer owns an isolated
// disposable directory. Never open an official world or a legacy directory.
struct HostState {
    Decoded data;
    std::unique_ptr<DiskHistoryIndex> history;
    Bytes committed;
    int slot{-1};
    bool degraded{};
};
inline HostState read_host_slot(const std::string& dir,const world_identity::Identity& id,
                                const Bytes& bytes,int slot){
    auto parsed=parse(bytes,id);
    auto index=std::make_unique<DiskHistoryIndex>(DiskHistoryIndex::load(
        dir,parsed.state->world.seed,parsed.prefix,parsed.state->world.next_citizen_id));
    auto data=admit(std::move(parsed),*index);
    return {std::move(data),std::move(index),bytes,slot,false};
}
inline bool valid_pair(const world_identity::Identity& id,const HostState& a,const HostState& b){
    if(a.data.generation==std::numeric_limits<std::uint64_t>::max()||
       b.data.generation!=a.data.generation+1)return false;
    const auto& old=*a.data.simulation;const auto& next=*b.data.simulation;
    const auto t=old.state().world.tick,u=next.state().world.tick;
    if(u<t||b.data.prefix<a.data.prefix)return false;
    if(u==t){
        const auto n=b.data.prefix-a.data.prefix;
        if(!n||n>old.state().world.archive_count)return false;
        return prepare_retirement(id,old.state(),old.observation(),*a.history,*b.history,
                                  a.data.generation,static_cast<std::size_t>(n))==b.committed;
    }
    if(b.data.prefix!=a.data.prefix||u-t>600)return false;
    auto replay=replay_integrated(old.state(),old.observation(),*a.history,u-t,next.state().cadence);
    return encode(id,replay->state(),replay->observation(),*a.history,b.data.generation)==b.committed;
}
inline HostState load_host(const std::string& dir,const world_identity::Identity& id){
    identified_checkpoint::HostSlots slots(dir,true);
    const auto a=slots.read(0),b=slots.read(1);
    HostState x,y;
    // Intact but semantically invalid data (including missing committed
    // history) is fatal. Only a torn/CRC-invalid slot permits read-only fallback.
    if(intact(a.bytes))x=read_host_slot(dir,id,a.bytes,0);
    if(intact(b.bytes))y=read_host_slot(dir,id,b.bytes,1);
    if(!x.data.simulation&&!y.data.simulation)throw std::runtime_error("no verified integrated archive");
    if(x.data.simulation&&y.data.simulation){
        if(x.data.generation<y.data.generation){
            if(!valid_pair(id,x,y))throw std::runtime_error("archive generation conflict");
            return y;
        }
        if(!valid_pair(id,y,x))throw std::runtime_error("archive generation conflict");
        return x;
    }
    if(x.data.simulation){x.degraded=!(x.data.generation==1&&b.missing);return x;}
    y.degraded=true;return y;
}
inline void require_budget(const std::string& dir,std::uint64_t next_id,std::size_t retired,
                           StorageBudget budget){
    const auto space=storage_space(dir);
    const auto extra=budget_mul(2,round_storage(limit,space.block));
    const auto need=budget_add(transaction_storage_bytes(next_id,retired,space.block),extra);
    if(std::min(space.available,budget.ceiling)<need)
        throw std::runtime_error("insufficient integrated archive storage");
}
inline HostState create_host(const std::string& dir,const world_identity::Identity& id,
                             const integrated::Simulation& sim,StorageBudget budget={}){
    if(!std::filesystem::is_empty(dir)||!sim.ready()||sim.state().world.tick||
       !integrated::valid(sim.state()))throw std::runtime_error("explicit creation requires empty directory and new world");
    const auto& w=sim.state().world;
    require_budget(dir,w.next_citizen_id,0,budget);
    const auto history=DiskHistoryIndex::load(dir,w.seed,0,w.next_citizen_id);
    identified_checkpoint::HostSlots slots(dir,true);
    slots.publish(0,encode(id,sim.state(),sim.observation(),history,1));
    return load_host(dir,id);
}
inline HostState publish_next(const std::string& dir,const world_identity::Identity& id,
                              const HostState& current,const Bytes& bytes){
    identified_checkpoint::HostSlots slots(dir,true);
    slots.publish(1-current.slot,bytes);
    auto verified=load_host(dir,id);
    if(verified.degraded||verified.committed!=bytes)
        throw std::runtime_error("integrated archive publication uncertain; reload required");
    return verified;
}
// Reload the authoritative slots on every bounded operation. Never advance
// past an uncommitted segment; resume its exact retirement instead.
inline HostState cycle_host(const std::string& dir,const world_identity::Identity& id,
                            std::uint64_t ticks,std::uint64_t cadence,StorageBudget budget={}){
    if(!ticks||ticks>600||!cadence)throw std::runtime_error("invalid cycle bounds");
    auto current=load_host(dir,id);
    if(current.degraded||current.data.generation==std::numeric_limits<std::uint64_t>::max())
        throw std::runtime_error("archive is read-only or generation exhausted");
    const auto& sim=*current.data.simulation;const auto& w=sim.state().world;
    const auto prefix=current.data.prefix;
    const auto pending=read_file(history_path(dir,prefix));
    if(!pending.missing||w.archive_count>=segment_capacity){
        const auto n=pending.missing?segment_capacity:decode_segment(pending.bytes).records.size();
        if(!n||n>w.archive_count)throw std::runtime_error("invalid pending retirement");
        require_budget(dir,w.next_citizen_id,n,budget);
        const HistorySegment batch{w.seed,prefix,{w.archive.begin(),w.archive.begin()+n}};
        // Existing publisher verifies exact bytes and refuses overwrite.
        publish_segment(dir,batch);
        auto index=DiskHistoryIndex::load(dir,w.seed,prefix+n,w.next_citizen_id);
        const auto bytes=prepare_retirement(id,sim.state(),sim.observation(),*current.history,index,
                                             current.data.generation,n);
        return publish_next(dir,id,current,bytes);
    }
    require_budget(dir,w.next_citizen_id,0,budget);
    auto advanced=replay_integrated(sim.state(),sim.observation(),*current.history,ticks,cadence);
    const auto bytes=encode(id,advanced->state(),advanced->observation(),*current.history,
                            current.data.generation+1);
    return publish_next(dir,id,current,bytes);
}
}
