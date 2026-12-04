#include "lab_full_run_storage.hpp"
#include "lab_full_runner.hpp"
#include "lab_full_archive_retirement.hpp"
#include "lab_horizon.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace fs=std::filesystem;
namespace lab=genesis::lab::full_engine;
namespace run=lab::run_storage;
namespace checkpoint=genesis::storage::lab_full_archive_checkpoint;
namespace history=genesis::storage::lab_full_history;
namespace {
struct Request {
    std::uint64_t seed{},target{},cadence{genesis::discovery::normal_cadence};
    fs::path output;
    bool resume{};
};
Request parse(int argc,char** argv) {
    Request request{};
    bool seed=false,years=false,tick=false,output=false;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        auto need=[&](const char* name) {
            if(i+1>=argc)throw std::runtime_error(std::string("missing ")+name);
            return std::string(argv[++i]);
        };
        if(arg=="--seed"){request.seed=run::number(need("--seed"),"seed");seed=true;}
        else if(arg=="--years") {
            const auto value=run::number(need("--years"),"years");
            if(!value||value>genesis::lab::max_civilization_years)
                throw std::runtime_error("years outside qualified horizon");
            request.target=value*genesis::ticks_per_year;years=true;
        } else if(arg=="--target-tick") {
            request.target=run::number(need("--target-tick"),"target tick");tick=true;
        } else if(arg=="--cadence")request.cadence=run::number(need("--cadence"),"cadence");
        else if(arg=="--output"){request.output=need("--output");output=true;}
        else if(arg=="--resume")request.resume=true;
        else throw std::runtime_error("unknown argument "+arg);
    }
    if(!seed||!output||!request.cadence||(years==tick)||
       !genesis::lab::horizon_valid(request.target,false))
        throw std::runtime_error("usage: lab-full-engine --seed N (--years N | --target-tick N) --output DIR [--cadence N] [--resume]");
    return request;
}
void report(const genesis::integrated::State& state,const history::DiskIndex& archive,
            const char* status) {
    const auto room=genesis::admission_headroom(state.world);
    const auto total_deaths=archive.count()+state.world.archive_count;
    std::cout<<"{\"scope\":\"full_engine_lab\",\"status\":\""<<status
             <<"\",\"tick\":"<<state.world.tick
             <<",\"requested_seed\":"<<state.founding.requested_seed
             <<",\"accepted_seed\":"<<state.world.seed
             <<",\"cadence\":"<<state.cadence
             <<",\"living\":"<<state.world.descendant_count+2
             <<",\"births\":"<<state.world.next_citizen_id-3
             <<",\"deaths\":"<<total_deaths
             <<",\"external_deaths\":"<<archive.count()
             <<",\"resident_deaths\":"<<state.world.archive_count
             <<",\"active_remaining\":"<<room.active_remaining
             <<",\"history_remaining\":"<<room.history_remaining
             <<",\"history_fingerprint\":"<<archive.fingerprint()<<"}"<<std::endl;
    if(!std::cout)throw std::runtime_error("status output failed");
}
}
int main(int argc,char** argv) {
    try {
        const auto request=parse(argc,argv);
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
        if(request.resume) {
            auto loaded=disk.load(request.seed,request.cadence);
            if(!checkpoint::install(*sim,*loaded.snapshot,loaded.history))
                throw std::runtime_error("external-history checkpoint restore rejected");
            archive.emplace(std::move(loaded.history));
            lineage.emplace(genesis::storage::ReplayLineage::build(sim->state().world,*archive));
            if(loaded.pending)
                lab::finish_pending_retirement(sim,*archive,*lineage,disk,*loaded.pending);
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
        root_text(run_dir/"accounting_gaps.csv",gaps.str());
        if(!request.resume)disk.save(sim->state(),*archive,true);
        lab::retire_completed_year(sim,*archive,*lineage,disk);
        std::uint64_t peak=sim->state().world.descendant_count+2;
        std::size_t segment_count=0;
        if(request.resume) {
            const auto ledger=run::reconcile_segments(segments_dir,sim->state().world.tick,
                request.seed,sim->state().world.seed,request.cadence);
            peak=ledger.peak;segment_count=ledger.committed.size();
        } else run::reconcile_segments(segments_dir,0,request.seed,sim->state().world.seed,request.cadence);
        const auto initial=genesis::admission_headroom(sim->state().world);
        if(!initial.valid)throw std::runtime_error("invalid initial admission headroom");
        if(!initial.active_remaining||!initial.history_remaining) {
            report(sim->state(),*archive,"capacity_stop");return 3;
        }
        auto finalize=[&](const genesis::integrated::State& state) {
            const auto laws=genesis::world_step::persistable_laws(request.cadence);
            const auto digest=lab::world_digest(state);
            std::ostringstream final;
            final<<"schema=3\nrequested_seed="<<request.seed<<"\naccepted_seed="<<state.world.seed
                 <<"\ntick="<<state.world.tick<<"\ncadence="<<request.cadence<<"\npeak="<<peak
                 <<"\nsegments="<<segment_count<<"\nsource_revision="<<run::source_revision()
                 <<"\nprofile_identity="<<checkpoint::profile_identity()
                 <<"\nexternal_deaths="<<archive->count()
                 <<"\nexternal_history_fingerprint="<<archive->fingerprint()
                 <<"\nresident_deaths="<<state.world.archive_count
                 <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
                 <<"\ndigest="<<digest<<"\nstatus=complete\n";
            for(std::size_t i=0;i<archive->causes().size();++i)
                final<<"external_death_cause_"<<i+1<<'='<<archive->causes()[i]<<'\n';
            run::immutable_text(run_dir/("final-"+std::to_string(state.world.tick)+".meta"),final.str());
            return digest;
        };
        if(sim->state().world.tick==request.target) {
            const auto digest=finalize(sim->state());
            std::cerr<<"summary requested="<<request.seed<<" accepted="<<sim->state().world.seed
                     <<" tick="<<sim->state().world.tick<<" digest="<<digest
                     <<" external_deaths="<<archive->count()
                     <<" history_fingerprint="<<archive->fingerprint()
                     <<" peak="<<peak<<" peak_rss_kb="<<lab::peak_rss_kb()<<" wall_ms=0\n";
            report(sim->state(),*archive,"complete");return 0;
        }
        const auto began=std::chrono::steady_clock::now();
        while(sim->state().world.tick<request.target) {
            const auto start=sim->state().world.tick;
            const auto next_year=(start/genesis::ticks_per_year+1)*genesis::ticks_per_year;
            const auto end=std::min(request.target,next_year);
            const auto paths=run::new_segment_paths(segments_dir,start,end);
            fs::create_directory(paths.first);
            const auto result=lab::run_segment(*sim,*archive,*lineage,request.seed,
                request.cadence,end,request.target,peak,paths.first);
            const auto segment_meta=run::segment_meta(request.seed,sim->state().world.seed,
                request.cadence,start,result.end_tick,result.peak,result.status,paths.first);
            run::write_atomic(paths.first/"segment.meta",segment_meta);
            run::sync_segment_contents(paths.first);
            run::rename_synced(paths.first,paths.second);
            lab::retire_completed_year(sim,*archive,*lineage,disk);
            disk.save(sim->state(),*archive);
            peak=result.peak;++segment_count;
            const auto room=genesis::admission_headroom(sim->state().world);
            if(!room.valid)throw std::runtime_error("invalid post-retirement admission accounting");
            const bool stopped=result.status=="capacity_stop"||
                !room.active_remaining||!room.history_remaining;
            report(sim->state(),*archive,stopped?"capacity_stop":result.status.c_str());
            if(stopped)return 3;
        }
        const auto& done=sim->state();
        const auto digest=finalize(done);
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
