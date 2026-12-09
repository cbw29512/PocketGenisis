#pragma once
#include "../storage/lab_full_host_archive_checkpoint.hpp"
#include "../core/admission_headroom.hpp"
#include <algorithm>

namespace genesis::lab::full_engine {
inline constexpr std::size_t history_retirement_batch=
    storage::lab_full_history::segment_capacity;

// Remove only a committed prefix from the resident death tail. The external
// segment is immutable and already appended to the verified disk index.
inline integrated::State retire_oldest(const integrated::State& source,std::size_t count) {
    if(!count||count>history_retirement_batch||count>source.world.archive_count)
        throw std::runtime_error("invalid full-engine history retirement size");
    integrated::State candidate=source;
    auto& world=candidate.world;
    const auto remaining=world.archive_count-count;
    for(std::size_t i=0;i<remaining;++i)world.archive[i]=world.archive[i+count];
    for(std::size_t i=remaining;i<world.archive_count;++i)world.archive[i]={};
    world.archive_count=remaining;
    candidate.knowledge.seen_archive=remaining;
    candidate.garden.archive_count_seen=static_cast<std::uint32_t>(remaining);
    return candidate;
}

inline storage::lab_full_history::Segment oldest_history_segment(
        const integrated::State& state,const storage::lab_full_history::DiskIndex& history,
        std::size_t maximum_count=history_retirement_batch) {
    if(!state.world.archive_count||!maximum_count||maximum_count>history_retirement_batch)
        throw std::runtime_error("invalid resident death archive retirement size");
    const auto count=std::min(maximum_count,state.world.archive_count);
    storage::lab_full_history::Segment segment{
        storage::lab_full_archive_checkpoint::profile_identity(),state.world.seed,
        history.count(),{}};
    segment.records.assign(state.world.archive.begin(),
        state.world.archive.begin()+static_cast<std::ptrdiff_t>(count));
    if(!storage::lab_full_history::valid_segment(segment))
        throw std::runtime_error("oldest resident history batch is invalid");
    return segment;
}

inline void apply_retirement(std::unique_ptr<integrated::Simulation>& sim,
        storage::lab_full_history::DiskIndex& history,storage::ReplayLineage& lineage,
        storage::lab_full_archive_checkpoint::HostArchiveCheckpoint& disk,
        const storage::lab_full_history::Segment& segment) {
    if(!sim||segment.seed!=sim->state().world.seed||segment.first!=history.count()||
       segment.records.empty()||segment.records.size()>history_retirement_batch)
        throw std::runtime_error("full-engine retirement transaction identity mismatch");
    // Check the complete canonical records before mutating the scratch index.
    // A valid segment with matching IDs but altered Citizen fields is not a retirement.
    const auto expected=oldest_history_segment(sim->state(),history,segment.records.size());
    if(storage::lab_full_history::encode(expected)!=storage::lab_full_history::encode(segment))
        throw std::runtime_error("full-engine retirement differs from resident death prefix");
    history.extend(sim->state().world.next_citizen_id);
    history.append(segment);
    auto candidate=retire_oldest(sim->state(),segment.records.size());
    candidate.world.supplies.external_dead_food=history.dead_food();
    candidate.world.supplies.external_dead_water=history.dead_water();
    lineage.refresh(candidate.world,history);
    if(!integrated::valid_with_population(candidate,[&](const World& world){
        return lineage.valid(world);
    }))throw std::runtime_error("retired full-engine candidate failed validation");
    auto next=std::make_unique<integrated::Simulation>();
    if(!next->restore_with_population(candidate,sim->observation(),[&](const World& world){
        return lineage.valid(world);
    }))throw std::runtime_error("retired full-engine candidate restore rejected");
    // The replacement checkpoint is durable before the live simulation owner
    // changes. A crash before this write leaves one recoverable pending segment.
    disk.save(next->state(),history);
    sim=std::move(next);
}

inline void finish_pending_retirement(std::unique_ptr<integrated::Simulation>& sim,
        storage::lab_full_history::DiskIndex& history,storage::ReplayLineage& lineage,
        storage::lab_full_archive_checkpoint::HostArchiveCheckpoint& disk,
        const storage::lab_full_history::Segment& pending) {
    apply_retirement(sim,history,lineage,disk,pending);
}

// Keep at least one full active-population budget available in the identity
// ledger. Retire in bounded batches; the final batch may be smaller than 64.
inline void retire_completed_year(std::unique_ptr<integrated::Simulation>& sim,
        storage::lab_full_history::DiskIndex& history,storage::ReplayLineage& lineage,
        storage::lab_full_archive_checkpoint::HostArchiveCheckpoint& disk) {
    for(;;) {
        const auto headroom=admission_headroom(sim->state().world);
        if(!headroom.valid)throw std::runtime_error("invalid admission headroom before history retirement");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Evidence and the resident checkpoint have already been committed.
        // Flush the entire death tail through the existing durable owner.
        const auto& state=sim->state();
        auto eligible=state.world.archive_count;
        // The existing current-event validator needs the actual same-tick
        // death records. Keep that suffix until the next committed tick.
        if(!state.deployments.records.empty()&&state.deployments.records.back().tick==state.world.tick)
            while(eligible&&state.world.archive[eligible-1].death_tick==state.world.tick)--eligible;
        if(!eligible)return;
        const auto count=std::min(history_retirement_batch,eligible);
#else
        if(headroom.history_remaining>=descendant_capacity)return;
        if(!sim->state().world.archive_count)
            throw std::runtime_error("history headroom exhausted without retireable deaths");
        const auto needed=static_cast<std::size_t>(descendant_capacity-headroom.history_remaining);
        const auto count=std::min({needed,history_retirement_batch,sim->state().world.archive_count});
#endif
        const auto segment=oldest_history_segment(sim->state(),history,count);
        disk.publish_history_segment(segment);
        apply_retirement(sim,history,lineage,disk,segment);
    }
}
}
