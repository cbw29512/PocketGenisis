#include "lab_full_engine_cli.hpp"
#include "lab_spectrum_catalog.hpp"
#include "lab_full_runner.hpp"
#include "lab_full_archive_retirement.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_full_military_retirement.hpp"
#endif
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <memory>
#include <optional>
#include <stdexcept>

namespace fs=std::filesystem;
namespace cli=genesis::lab::full_engine::cli;
namespace lab=genesis::lab::full_engine;
namespace run=genesis::lab::full_engine::run_storage;
namespace checkpoint=genesis::storage::lab_full_archive_checkpoint;
namespace history=genesis::storage::lab_full_history;

int main(int argc,char** argv) {
    try {
        const auto request=cli::parse(argc,argv);
        const auto run_dir=request.output/("seed-"+std::to_string(request.seed));
        const auto checkpoint_dir=run_dir/"checkpoint";
        const auto segments_dir=run_dir/"segments";
        if(request.resume) {
            if(!fs::is_directory(run_dir)||!fs::is_directory(checkpoint_dir)||
               !fs::is_directory(segments_dir))
                throw std::runtime_error("resume requires an existing experiment");
        } else {
            if(fs::exists(run_dir))
                throw std::runtime_error("create refuses an existing experiment directory");
            fs::create_directories(checkpoint_dir);
            fs::create_directories(segments_dir);
        }
        checkpoint::HostArchiveCheckpoint disk(checkpoint_dir.string());
        auto sim=std::make_unique<genesis::integrated::Simulation>();
        std::optional<history::DiskIndex> archive;
        std::optional<genesis::storage::ReplayLineage> lineage;
        std::optional<history::Segment> pending_retirement;
        if(request.resume) {
            auto loaded=disk.load(request.seed,request.cadence);
            if(!checkpoint::install(*sim,*loaded.snapshot,loaded.history))
                throw std::runtime_error("external-history checkpoint restore rejected");
            archive.emplace(std::move(loaded.history));
            lineage.emplace(genesis::storage::ReplayLineage::build_verified(sim->state().world,*archive));
            pending_retirement=std::move(loaded.pending);
            if(request.target<sim->state().world.tick)
                throw std::runtime_error("resume target precedes committed checkpoint");
        } else {
            if(!sim->create(request.seed))throw std::runtime_error("founding rejected");
            if(!sim->configure_cadence(request.cadence))
                throw std::runtime_error("initial cadence binding failed");
            archive.emplace(history::DiskIndex::load(checkpoint_dir.string(),sim->state().world.seed,
                0,sim->state().world.next_citizen_id,checkpoint::profile_identity()));
            lineage.emplace(genesis::storage::ReplayLineage::build(sim->state().world,*archive));
        }
        const auto meta=run::run_meta(request.seed,sim->state().world.seed,request.cadence);
        std::ostringstream catalog,gaps;
        lab::write_event_catalog(catalog);lab::write_accounting_gaps(gaps);
        auto root_text=[&](const fs::path& path,const std::string& value) {
            if(request.resume)run::verify_immutable_text(path,value);
            else run::immutable_text(path,value);
        };
        root_text(run_dir/"run.meta",meta);
        root_text(run_dir/"event_catalog.csv",catalog.str());
        std::ostringstream spectrum;
        lab::write_spectrum_catalog(spectrum);
        root_text(run_dir/"event_spectrum_proposals.csv",spectrum.str());
        root_text(run_dir/"accounting_gaps.csv",gaps.str());
        if(!request.resume) {
            disk.save(sim->state(),*archive,true);
            // Creation uses the strict resident-only owner. Install the verified
            // tick-zero checkpoint to enable the external-history step path.
            auto loaded=disk.load(request.seed,request.cadence);
            auto external=std::make_unique<genesis::integrated::Simulation>();
            if(loaded.pending||!checkpoint::install(*external,*loaded.snapshot,loaded.history))
                throw std::runtime_error("initial external-history checkpoint restore rejected");
            sim=std::move(external);
            archive.emplace(std::move(loaded.history));
            lineage.emplace(genesis::storage::ReplayLineage::build_verified(sim->state().world,*archive));
        }
        std::uint64_t peak=sim->state().world.descendant_count+2;
        std::size_t segment_count=0;
        if(request.resume) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto military_prefix=genesis::lab::military_history::write(nullptr,sim->state());
            const auto& retired_production=sim->state().military_stock.protective_archived;
            genesis::lab::military_history::ProductionProof production_proof{
                retired_production.totals.trials.attempts,sim->state().world.seed,
                sim->state().world.next_citizen_id,{}};
            genesis::lab::military_history::ProposalProof proposal_proof{};
            proposal_proof.target=sim->state().strategic_decisions.retired;
            proposal_proof.seed=sim->state().world.seed;
            proposal_proof.next_id=sim->state().world.next_citizen_id;
            auto event_proof=std::make_unique<genesis::lab::military_history::EventProof>();
            event_proof->target=genesis::lab::military_history::retired_cursors(sim->state());
            event_proof->seed=sim->state().world.seed;
            event_proof->next_id=sim->state().world.next_citizen_id;
            event_proof->checkpoint_tick=sim->state().world.tick;
#endif
            const auto ledger=run::reconcile_segments(segments_dir,sim->state().world.tick,
                request.seed,sim->state().world.seed,request.cadence
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                ,&military_prefix,&production_proof,&retired_production,
                &proposal_proof,&sim->state().strategic_decisions,event_proof.get(),&sim->state(),&*archive
#endif
                );
            peak=ledger.peak;segment_count=ledger.committed.size();
        } else run::reconcile_segments(segments_dir,0,request.seed,sim->state().world.seed,request.cadence);
        // Provenance and committed evidence must be verified before a resume
        // request can publish any replacement checkpoint or history segment.
        if(pending_retirement)
            lab::finish_pending_retirement(sim,*archive,*lineage,disk,*pending_retirement);
        lab::retire_completed_year(sim,*archive,*lineage,disk);
        const auto initial=genesis::admission_headroom(sim->state().world);
        if(!initial.valid)throw std::runtime_error("invalid initial admission headroom");
        if(!initial.active_remaining||!initial.history_remaining) {
            cli::report(sim->state(),*archive,"capacity_stop");return 3;
        }
        if(sim->state().world.tick==request.target) {
            const auto digest=cli::finalize(request,run_dir,sim->state(),*archive,peak,segment_count);
            std::cerr<<"summary requested="<<request.seed<<" accepted="<<sim->state().world.seed
                     <<" tick="<<sim->state().world.tick<<" digest="<<digest
                     <<" external_deaths="<<archive->count()
                     <<" history_fingerprint="<<archive->fingerprint()
                     <<" peak="<<peak<<" peak_rss_kb="<<lab::peak_rss_kb()<<" wall_ms=0\n";
            cli::report(sim->state(),*archive,"complete");return 0;
        }
        // Reconstruct names and record longevity once from the verified
        // lifetime history, not once per year or from the resident tail alone.
        lab::LifetimeEvidence lifetime(sim->state().world,*archive,run_dir.string());
        const auto began=std::chrono::steady_clock::now();
        while(sim->state().world.tick<request.target) {
            const auto start=sim->state().world.tick;
            const auto next_year=(start/genesis::ticks_per_year+1)*genesis::ticks_per_year;
            const auto end=std::min(request.target,next_year);
            const auto paths=run::new_segment_paths(segments_dir,start,end);
            fs::create_directory(paths.first);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto military_before=genesis::lab::military_history::write(nullptr,sim->state());
            auto individual_before=genesis::lab::military_individual::capture(sim->state());
#endif
            const auto result=lab::run_segment(*sim,*archive,*lineage,request.seed,
                request.cadence,end,request.target,peak,paths.first,lifetime);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto military_committed=[&](){
                namespace military_history=genesis::lab::military_history;
                std::ifstream in(paths.first/("seed-"+std::to_string(request.seed)+".military-history.csv"));
                if(!in)throw std::runtime_error("cannot open new military evidence");
                const auto verified=military_history::read_segment(in,start,result.end_tick,military_before);
                if(!military_history::equal(verified,military_history::write(nullptr,sim->state())))
                    throw std::runtime_error("new military evidence does not match resident checkpoint");
                return verified;
            }();
            {
                namespace individual=genesis::lab::military_individual;
                individual::Proof proof{std::move(individual_before),0};
                std::ifstream in(paths.first/("seed-"+std::to_string(request.seed)+".military-individual.csv"));
                if(!in)throw std::runtime_error("cannot open individual military evidence");
                individual::read_segment(in,start,result.end_tick,sim->state().world.seed,
                    sim->state().world.next_citizen_id,proof,[&](std::uint64_t id){
                        return individual::find_death(sim->state(),*archive,id);
                    });
                if(!proof.matches(sim->state())||proof.deaths!=individual::resident_deaths(sim->state(),start))
                    throw std::runtime_error("individual military evidence differs from actual segment state");
            }
#endif
            const auto segment_meta=run::segment_meta(request.seed,sim->state().world.seed,
                request.cadence,start,result.end_tick,result.peak,result.status,paths.first);
            run::write_atomic(paths.first/"segment.meta",segment_meta);
            run::sync_segment_contents(paths.first);
            // A storage-pressure boundary can end before the planned year.
            // Publish a name matching its actual committed tick range.
            const auto committed=result.end_tick==end?paths.second:
                run::new_segment_paths(segments_dir,start,result.end_tick).second;
            run::rename_synced(paths.first,committed);
            // Commit the complete new-year state before publishing any history
            // retirement segment. A pending segment must always match the
            // resident archive in the last committed checkpoint.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            lab::commit_military_boundary(sim,*archive,*lineage,disk,military_committed);
#else
            disk.save(sim->state(),*archive);
#endif
            lab::retire_completed_year(sim,*archive,*lineage,disk);
            peak=result.peak;++segment_count;
            const auto room=genesis::admission_headroom(sim->state().world);
            if(!room.valid)throw std::runtime_error("invalid post-retirement admission accounting");
            const bool stopped=result.status=="capacity_stop"||
                !room.active_remaining||!room.history_remaining;
            cli::report(sim->state(),*archive,stopped?"capacity_stop":result.status.c_str());
            if(stopped)return 3;
        }
        const auto& done=sim->state();
        const auto digest=cli::finalize(request,run_dir,done,*archive,peak,segment_count);
        const auto wall_ms=static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-began).count());
        std::cerr<<"summary requested="<<request.seed<<" accepted="<<done.world.seed
                 <<" tick="<<done.world.tick<<" digest="<<digest
                 <<" external_deaths="<<archive->count()
                 <<" history_fingerprint="<<archive->fingerprint()
                 <<" peak="<<peak<<" peak_rss_kb="<<lab::peak_rss_kb()
                 <<" wall_ms="<<wall_ms<<'\n';
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"LAB FULL ENGINE FAILED "<<error.what()<<'\n';return 1;
    }
}
