#pragma once
#include "lab_full_run_storage.hpp"
#include "lab_full_statistics.hpp"
#include "lab_horizon.hpp"
#include "../storage/lab_full_history_index.hpp"
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace genesis::lab::full_engine::cli {
namespace fs=std::filesystem;
namespace run=run_storage;
namespace checkpoint=storage::lab_full_archive_checkpoint;
namespace history=storage::lab_full_history;
struct Request {
    std::uint64_t seed{},target{},cadence{discovery::normal_cadence};
    fs::path output;
    bool resume{};
};
inline Request parse(int argc,char** argv) {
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
            if(!value||value>max_civilization_years)
                throw std::runtime_error("years outside qualified horizon");
            request.target=value*ticks_per_year;years=true;
        } else if(arg=="--target-tick") {
            request.target=run::number(need("--target-tick"),"target tick");tick=true;
        } else if(arg=="--cadence")request.cadence=run::number(need("--cadence"),"cadence");
        else if(arg=="--output"){request.output=need("--output");output=true;}
        else if(arg=="--resume")request.resume=true;
        else throw std::runtime_error("unknown argument "+arg);
    }
    if(!seed||!output||!request.cadence||(years==tick)||
       !horizon_valid(request.target,false))
        throw std::runtime_error("usage: lab-full-engine --seed N (--years N | --target-tick N) --output DIR [--cadence N] [--resume]");
    return request;
}
inline void report(const integrated::State& state,const history::DiskIndex& archive,
                   const char* status) {
    const auto room=admission_headroom(state.world);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    const auto issued=state.world.next_citizen_id-3;
    if(!state.garden.genesis_count||state.garden.genesis_count>issued/genesis_cohort_size)
        throw std::runtime_error("invalid Genesis status counters");
    const auto created=state.garden.genesis_count*genesis_cohort_size;
#endif
    std::cout<<"{\"scope\":\"full_engine_lab\",\"status\":\""<<status
             <<"\",\"tick\":"<<state.world.tick
             <<",\"requested_seed\":"<<state.founding.requested_seed
             <<",\"accepted_seed\":"<<state.world.seed
             <<",\"cadence\":"<<state.cadence
             <<",\"living\":"<<state.world.descendant_count+2
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
             <<",\"births\":"<<issued-created<<",\"created\":"<<created
             <<",\"genesis_count\":"<<state.garden.genesis_count
#else
             <<",\"births\":"<<state.world.next_citizen_id-3
#endif
             <<",\"deaths\":"<<archive.count()+state.world.archive_count
             <<",\"external_deaths\":"<<archive.count()
             <<",\"resident_deaths\":"<<state.world.archive_count
             <<",\"active_remaining\":"<<room.active_remaining
             <<",\"history_remaining\":"<<room.history_remaining
             <<",\"history_fingerprint\":"<<archive.fingerprint()<<"}"<<std::endl;
    if(!std::cout)throw std::runtime_error("status output failed");
}
inline std::uint64_t finalize(const Request& request,const fs::path& run_dir,
        const integrated::State& state,history::DiskIndex& archive,
        std::uint64_t peak,std::size_t segment_count) {
    const auto laws=world_step::persistable_laws(request.cadence);
    // Bind the final digest to the canonical external-history checkpoint,
    // including its immutable prefix fingerprint. Never silently emit zero
    // when the resident-only legacy codec cannot encode retired identities.
    const auto bytes=checkpoint::encode(state,archive);
    std::uint64_t digest=UINT64_C(14695981039346656037);
    for(const auto byte:bytes){digest^=byte;digest*=UINT64_C(1099511628211);}
    std::ostringstream final;
    final<<"schema=3\nrequested_seed="<<request.seed<<"\naccepted_seed="<<state.world.seed
         <<"\ntick="<<state.world.tick<<"\ncadence="<<request.cadence<<"\npeak="<<peak
         <<"\nsegments="<<segment_count<<"\nsource_revision="<<run::source_revision()
         <<"\nprofile_identity="<<checkpoint::profile_identity()
         <<"\nexternal_deaths="<<archive.count()
         <<"\nexternal_history_fingerprint="<<archive.fingerprint()
         <<"\nresident_deaths="<<state.world.archive_count
         <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
         <<"\ndigest="<<digest<<"\nstatus=complete\n";
    for(std::size_t i=0;i<archive.causes().size();++i)
        final<<"external_death_cause_"<<i+1<<'='<<archive.causes()[i]<<'\n';
    run::immutable_text(run_dir/("final-"+std::to_string(state.world.tick)+".meta"),final.str());
    return digest;
}
}
