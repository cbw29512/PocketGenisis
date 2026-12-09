#pragma once
#include "lab_full_archive_retirement.hpp"
#include "lab_military_history.hpp"
#include <memory>
#include <stdexcept>
#include <iostream>

namespace genesis::lab::full_engine {
// Called only after the new evidence directory has been synced and renamed.
// Compact before the first checkpoint at this tick, not as an arbitrary
// same-tick replacement. Preserve the existing death-retirement protocol.
inline void commit_military_boundary(std::unique_ptr<integrated::Simulation>& sim,
        storage::lab_full_history::DiskIndex& history,
        const storage::ReplayLineage& lineage,
        storage::lab_full_archive_checkpoint::HostArchiveCheckpoint& disk,
        const military_history::Prefix& committed) {
    const auto& rows=sim->state().military_stock.protective_history;
    // A single tick group cannot retire. Avoid allocating a full world copy.
    if(rows.size()<2||rows.front().trial.tick==rows.back().trial.tick){
        disk.save(sim->state(),history);
        return;
    }
    // Stage on the heap: compaction must not mutate the active simulation
    // until validation and the durable checkpoint have both succeeded.
    auto candidate=std::make_unique<integrated::State>(sim->state());
    const auto count=military_history::compact_production(*candidate,committed);
    if(!count){
        disk.save(sim->state(),history);
        return;
    }
    auto next=std::make_unique<integrated::Simulation>();
    if(!next->restore_with_population(*candidate,sim->observation(),[&](const World& world){
        return lineage.valid(world);
    }))throw std::runtime_error("compacted manufacturing candidate restore rejected");
    if(!military_history::equal(military_history::write(nullptr,next->state()),committed))
        throw std::runtime_error("restored manufacturing history differs from committed evidence");
    disk.save(next->state(),history);
    sim=std::move(next);
    std::cerr<<"manufacturing_retirement tick="<<sim->state().world.tick
             <<" records="<<count<<'\n';
}
}
