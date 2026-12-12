#pragma once
#ifndef PG_LAB_FAT_EVIDENCE_EXPERIMENT
#error "The qualified FAT journal candidate requires bounded evidence streams"
#endif
#include "lab_full_runner.hpp"
#include "lab_full_archive_retirement_core.hpp"
#include "lab_full_journal_commitment.hpp"
#include "../storage/lab_full_fat_history.hpp"

namespace genesis::lab::full_engine {
// Explicit disposable host qualification path for the real FAT archive
// and source receipt writer. The host segment envelope is deliberately
// retained: physical FAT publication/power-loss and capacity qualification
// are not implied. Never use this wrapper for an official world.
class FatRuntimeJournal {
    std::filesystem::path segment_directory_;
    storage::lab_full_device::DeviceArchiveCheckpoint checkpoint_;
    std::uint64_t seed_,cadence_;
    storage::world_identity::Identity identity_;
    // Bind every actual source segment to the independent world identity,
    // not merely the requested seed (two worlds may share a seed).
    static constexpr const char* identity_name="journal-identity.pgim";
    std::string identity_bytes() const{
        const auto bytes=storage::identity_manifest::encode(identity_);
        return std::string(bytes.begin(),bytes.end());
    }
    using Prefix=storage::lab_full_device::JournalPrefix;
    struct Verified {run_storage::Ledger ledger;Prefix prefix;};
    Verified reconcile(std::uint64_t tick,std::uint64_t accepted,
                       std::uint64_t prior_tick,const Prefix& prior){
        run_storage::JournalFingerprint chain;
        auto ledger=run_storage::reconcile_segments_checked(segment_directory_,tick,seed_,accepted,cadence_,
            [&](const run_storage::Ledger& validated){
                bool matched=prior_tick==0&&prior==Prefix{};
                for(const auto& segment:validated.committed){
                    run_storage::verify_immutable_text(segment.path/identity_name,identity_bytes());
                    chain.append(segment);
                    if(segment.end==prior_tick)matched=chain.prefix()==prior;
                }
                // Check the actual prior commitment before quarantining
                // anything or admitting a further checkpoint.
                if(!matched)throw std::runtime_error("checkpoint-bound journal prefix mismatch");
            });
        return {std::move(ledger),chain.prefix()};
    }
public:
    using Index=storage::lab_full_device::FatHistoryIndex;
    FatRuntimeJournal(const std::string& directory,const storage::world_identity::Identity& id,
                      std::uint64_t seed,std::uint64_t cadence,std::function<std::uint64_t()> available):
        segment_directory_(std::filesystem::path(directory)/"segments"),
        checkpoint_(directory,id,std::move(available),true),seed_(seed),cadence_(cadence),identity_(id){}
    // Creation is explicit and the independent identity must be installed
    // before opening the scratch indexes or evidence directory.
    void create_manifest(){
        checkpoint_.create_manifest();
        if(!std::filesystem::create_directory(segment_directory_))
            throw std::runtime_error("FAT runtime journal directory already exists");
    }
    Index history_index(const integrated::State& state) const{
        return checkpoint_.history_index(state.world.seed,0,state.world.next_citizen_id);
    }
    storage::lab_full_device::Saved create(const integrated::State& state,Index& index){
        if(state.founding.requested_seed!=seed_||state.cadence!=cadence_||state.world.tick)
            throw std::runtime_error("FAT runtime origin mismatch");
        const auto verified=reconcile(0,state.world.seed,0,Prefix{});
        return checkpoint_.save_with_journal(state,index,verified.prefix,true);
    }
    storage::lab_full_device::ArchiveLoaded load(){
        auto loaded=checkpoint_.load(seed_,cadence_);
        // Never admit a checkpoint whose actual evidence prefix is missing.
        if(!loaded.journal)throw std::runtime_error("checkpoint lacks journal commitment");
        reconcile(loaded.snapshot->context.tick,loaded.snapshot->context.seed,
                  loaded.snapshot->context.tick,*loaded.journal);
        return loaded;
    }
    // Finish an interrupted immutable archive retirement only after the
    // selected checkpoint and its world-bound event prefix have validated.
    void recover_retirement(std::unique_ptr<integrated::Simulation>& sim,
            storage::lab_full_device::ArchiveLoaded& loaded,storage::ReplayLineage& lineage){
        if(!sim||!loaded.snapshot||(loaded.degraded&&loaded.generation!=1)||
           sim->state().world.tick!=loaded.snapshot->context.tick)
            throw std::runtime_error("FAT runtime recovery origin mismatch");
        if(!loaded.journal)throw std::runtime_error("recovery lacks journal commitment");
        reconcile(sim->state().world.tick,sim->state().world.seed,sim->state().world.tick,*loaded.journal);
        if(loaded.pending){
            finish_pending_retirement(sim,loaded.history,lineage,checkpoint_,*loaded.pending);
            loaded.pending.reset();
        }
        retire_completed_year(sim,loaded.history,lineage,checkpoint_);
    }
    SegmentResult run_and_commit(std::unique_ptr<integrated::Simulation>& owner,Index& index,
            storage::ReplayLineage& lineage,std::uint64_t end,std::uint64_t target,
            LifetimeEvidence& lifetime){
        if(!owner)throw std::runtime_error("missing FAT runtime owner");
        auto& sim=*owner;
        const auto start=sim.state().world.tick;
        if(end<=start||end>target||end-start>ticks_per_year-start%ticks_per_year||
           !lifetime.names.covers(sim.state().world.seed,sim.state().world.next_citizen_id)||
           sim.state().founding.requested_seed!=seed_||
           sim.state().cadence!=cadence_)
            throw std::runtime_error("FAT runtime journal range or identity mismatch");
        // A new transaction is admitted only from the actual durable state.
        // Check the real selected checkpoint and history, not only its tick.
        // Release the separate scratch index and snapshot before advancing.
        Prefix prior_prefix;
        {
            auto prior=load();
            if(prior.pending||(prior.degraded&&prior.generation!=1)||prior.snapshot->context.tick!=start||
               storage::lab_full_archive_checkpoint::encode(sim.state(),index)!=
                 storage::lab_full_archive_checkpoint::encode(*prior.snapshot->state,prior.history))
                throw std::runtime_error("FAT runtime origin is not the current committed checkpoint");
            prior_prefix=*prior.journal;
        }
        const auto verified=reconcile(start,sim.state().world.seed,start,prior_prefix);
        const auto paths=run_storage::new_segment_paths(segment_directory_,start,end);
        if(!std::filesystem::create_directory(paths.first))
            throw std::runtime_error("FAT runtime pending evidence directory already exists");
        const auto result=run_segment(sim,index,lineage,seed_,cadence_,end,target,verified.ledger.peak,
                                      paths.first,lifetime);
        run_storage::immutable_text(paths.first/identity_name,identity_bytes());
        const auto meta=run_storage::segment_meta(seed_,sim.state().world.seed,cadence_,start,
            result.end_tick,result.peak,result.status,paths.first);
        run_storage::write_atomic(paths.first/"segment.meta",meta);
        run_storage::sync_segment_contents(paths.first);
        const auto committed=result.end_tick==end?paths.second:
            run_storage::new_segment_paths(segment_directory_,start,result.end_tick).second;
        run_storage::rename_synced(paths.first,committed);
        // Validate the complete new owner evidence prefix before the
        // alternating checkpoint can refer to it. An interruption before
        // checkpoint publication makes only the future segment uncommitted.
        const auto committed_prefix=reconcile(result.end_tick,sim.state().world.seed,start,prior_prefix);
        checkpoint_.save_with_journal(sim.state(),index,committed_prefix.prefix);
        // The event segment and resident deaths are committed before the
        // same existing archive owner retires anything. A crash leaves at
        // most one recoverable pending segment.
        retire_completed_year(owner,index,lineage,checkpoint_);
        return result;
    }
};
}
