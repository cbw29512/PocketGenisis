#include "lab_full_run_storage.hpp"
#include "lab_full_runner.hpp"
#include "../storage/lab_full_host_checkpoint.hpp"
#include "lab_horizon.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <memory>
#include <string>
namespace fs=std::filesystem;
namespace run=genesis::lab::full_engine::run_storage;
namespace checkpoint=genesis::storage::lab_full_checkpoint;
namespace {
struct Request{std::uint64_t seed{},target{},cadence{genesis::discovery::normal_cadence};fs::path output;bool resume{};};
Request parse(int argc,char** argv){
    Request r{};bool seed=false,years=false,tick=false,out=false;
    for(int i=1;i<argc;++i){
        const std::string arg=argv[i];
        auto need=[&](const char* name){if(i+1>=argc)throw std::runtime_error(std::string("missing ")+name);return std::string(argv[++i]);};
        if(arg=="--seed"){r.seed=run::number(need("--seed"),"seed");seed=true;}
        else if(arg=="--years"){const auto n=run::number(need("--years"),"years");if(!n||n>genesis::lab::max_civilization_years)throw std::runtime_error("years outside qualified horizon");r.target=n*genesis::ticks_per_year;years=true;}
        else if(arg=="--target-tick"){r.target=run::number(need("--target-tick"),"target tick");tick=true;}
        else if(arg=="--cadence")r.cadence=run::number(need("--cadence"),"cadence");
        else if(arg=="--output"){r.output=need("--output");out=true;}
        else if(arg=="--resume")r.resume=true;
        else throw std::runtime_error("unknown argument "+arg);
    }
    if(!seed||!out||!r.cadence||(years==tick)||!genesis::lab::horizon_valid(r.target,false))
        throw std::runtime_error("usage: lab-full-engine --seed N (--years N | --target-tick N) --output DIR [--cadence N] [--resume]");
    return r;
}
void report(const genesis::integrated::State& s,const char* status){
    const auto room=genesis::admission_headroom(s.world);
    std::cout<<"{\"scope\":\"full_engine_lab\",\"status\":\""<<status
             <<"\",\"tick\":"<<s.world.tick<<",\"requested_seed\":"<<s.founding.requested_seed
             <<",\"accepted_seed\":"<<s.world.seed<<",\"cadence\":"<<s.cadence
             <<",\"living\":"<<s.world.descendant_count+2
             <<",\"active_remaining\":"<<room.active_remaining
             <<",\"history_remaining\":"<<room.history_remaining<<"}"<<std::endl;
    if(!std::cout)throw std::runtime_error("status output failed");
}
}
int main(int argc,char** argv){
    try{
        const auto r=parse(argc,argv);
        const auto run_dir=r.output/("seed-"+std::to_string(r.seed));
        const auto checkpoint_dir=run_dir/"checkpoint",segments_dir=run_dir/"segments";
        auto sim=std::make_unique<genesis::integrated::Simulation>();
        if(r.resume){
            if(!fs::is_directory(run_dir)||!fs::is_directory(checkpoint_dir)||!fs::is_directory(segments_dir))
                throw std::runtime_error("resume requires an existing experiment");
        }else{
            if(fs::exists(run_dir))throw std::runtime_error("create refuses an existing experiment directory");
            if(!sim->create(r.seed))throw std::runtime_error("founding rejected");
            if(!sim->configure_cadence(r.cadence))throw std::runtime_error("initial cadence binding failed");
            fs::create_directories(checkpoint_dir);fs::create_directories(segments_dir);
        }
        checkpoint::HostCheckpoint disk(checkpoint_dir.string());
        std::uint64_t peak=sim->state().world.descendant_count+2;
        std::size_t segment_count=0;
        if(r.resume){
            const auto saved=disk.load(r.seed,r.cadence);
            if(!checkpoint::install(*sim,*saved))throw std::runtime_error("checkpoint restore rejected");
            if(sim->state().world.tick>r.target)throw std::runtime_error("target precedes committed checkpoint");
        }else{
            // Commit the initial state before any simulation work. Interrupted
            // first-year runs can now resume without regenerating the world.
            disk.save(sim->state(),true);
        }
        const auto meta=run::run_meta(r.seed,sim->state().world.seed,r.cadence);
        std::ostringstream catalog,gaps;genesis::lab::full_engine::write_event_catalog(catalog);
        genesis::lab::full_engine::write_accounting_gaps(gaps);
        auto root_text=[&](const fs::path& path,const std::string& content){
            if(r.resume)run::verify_immutable_text(path,content);
            else run::immutable_text(path,content);
        };
        // Resume must prove these files already exist and match. It must never
        // silently reconstruct missing provenance or catalog evidence.
        root_text(run_dir/"run.meta",meta);
        root_text(run_dir/"event_catalog.csv",catalog.str());
        root_text(run_dir/"accounting_gaps.csv",gaps.str());
        if(r.resume){
            const auto ledger=run::reconcile_segments(segments_dir,sim->state().world.tick,
                r.seed,sim->state().world.seed,r.cadence);
            peak=ledger.peak;segment_count=ledger.committed.size();
        }else{
            run::reconcile_segments(segments_dir,0,r.seed,sim->state().world.seed,r.cadence);
        }
        const auto initial_room=genesis::admission_headroom(sim->state().world);
        if(!initial_room.valid)throw std::runtime_error("invalid initial admission headroom");
        if(!initial_room.active_remaining||!initial_room.history_remaining){
            report(sim->state(),"capacity_stop");return 3;
        }
        auto finalize=[&](const genesis::integrated::State& done){
            const auto laws=genesis::world_step::persistable_laws(r.cadence);
            const auto digest=genesis::lab::full_engine::world_digest(done);
            std::ostringstream final;
            final<<"schema=2\nrequested_seed="<<r.seed<<"\naccepted_seed="<<done.world.seed
                 <<"\ntick="<<done.world.tick<<"\ncadence="<<r.cadence<<"\npeak="<<peak
                 <<"\nsegments="<<segment_count<<"\nsource_revision="<<run::source_revision()
                 <<"\nprofile_identity="<<checkpoint::profile_identity()
                 <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
                 <<"\ndigest="<<digest<<"\nstatus=complete\n";
            run::immutable_text(run_dir/("final-"+std::to_string(done.world.tick)+".meta"),final.str());
            return digest;
        };
        if(sim->state().world.tick==r.target){
            const auto digest=finalize(sim->state());
            std::cerr<<"summary requested="<<r.seed<<" accepted="<<sim->state().world.seed
                     <<" tick="<<sim->state().world.tick<<" digest="<<digest<<" peak="<<peak
                     <<" peak_rss_kb="<<genesis::lab::full_engine::peak_rss_kb()<<" wall_ms=0\n";
            report(sim->state(),"complete");return 0;
        }
        const auto began=std::chrono::steady_clock::now();
        while(sim->state().world.tick<r.target){
            const auto start=sim->state().world.tick;
            const auto next_year=(start/genesis::ticks_per_year+1)*genesis::ticks_per_year;
            const auto end=std::min(r.target,next_year);
            const auto paths=run::new_segment_paths(segments_dir,start,end);
            fs::create_directory(paths.first);
            const auto result=genesis::lab::full_engine::run_segment(*sim,r.seed,r.cadence,end,peak,paths.first);
            const auto meta=run::segment_meta(r.seed,sim->state().world.seed,r.cadence,
                start,result.end_tick,result.peak,result.status,paths.first);
            run::write_atomic(paths.first/"segment.meta",meta);
            run::sync_segment_contents(paths.first);
            run::rename_synced(paths.first,paths.second);
            disk.save(sim->state());
            peak=result.peak;++segment_count;
            report(sim->state(),result.status.c_str());
            if(result.status=="capacity_stop")return 3;
        }
        const auto& done=sim->state();
        const auto digest=finalize(done);
        const auto wall_ms=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-began).count());
        std::cerr<<"summary requested="<<r.seed<<" accepted="<<done.world.seed
                 <<" tick="<<done.world.tick<<" digest="<<digest<<" peak="<<peak
                 <<" peak_rss_kb="<<genesis::lab::full_engine::peak_rss_kb()
                 <<" wall_ms="<<wall_ms<<'\n';
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"LAB FULL ENGINE FAILED "<<e.what()<<'\n';return 1;
    }
}
