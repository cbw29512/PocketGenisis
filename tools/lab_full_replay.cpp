// Disposable full-engine state replay diagnostic. Not an official world runner
// and not a continuation of the historical CSV/website evidence stream.
#include "lab_full_profile.hpp"
// Initialize integrated layout flags before any header includes World.
#include "../storage/lab_full_host_checkpoint.hpp"
#include "lab_horizon.hpp"
#include "../core/admission_headroom.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace checkpoint=genesis::storage::lab_full_checkpoint;
namespace {
struct Request {
    std::string mode,directory;
    std::uint64_t seed{},target{},cadence{};
};
std::uint64_t number(const char* raw){
    const std::string value(raw);
    if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("expected unsigned integer");
    return std::stoull(value);
}
Request parse(int argc,char** argv){
    if(argc!=6)throw std::runtime_error(
        "usage: lab-full-replay create|resume DIR SEED TARGET_TICK CADENCE");
    Request r{argv[1],argv[2],number(argv[3]),number(argv[4]),number(argv[5])};
    if((r.mode!="create"&&r.mode!="resume")||!r.cadence||
       !genesis::lab::horizon_valid(r.target,false))
        throw std::runtime_error("invalid replay mode, cadence or target tick");
    return r;
}
void report(const genesis::integrated::State& s,const char* status){
    const auto room=genesis::admission_headroom(s.world);
    std::cout<<"{\"scope\":\"disposable_state_replay\",\"history_continuation\":false"
             <<",\"status\":\""<<status<<"\",\"tick\":"<<s.world.tick
             <<",\"requested_seed\":"<<s.founding.requested_seed
             <<",\"accepted_seed\":"<<s.world.seed<<",\"cadence\":"<<s.cadence
             <<",\"living\":"<<s.world.descendant_count+2
             <<",\"active_remaining\":"<<room.active_remaining
             <<",\"history_remaining\":"<<room.history_remaining<<"}"<<std::endl;
    if(!std::cout)throw std::runtime_error("replay status output failed");
}
}
int main(int argc,char** argv){
    try{
        const auto r=parse(argc,argv);
        // The caller must create a fresh, dedicated experiment directory.
        // The existing POSIX adapter holds its exclusive lock for the run.
        checkpoint::HostCheckpoint disk(r.directory);
        auto sim=std::make_unique<genesis::integrated::Simulation>();
        const bool creating=r.mode=="create";
        if(creating){
            if(!std::filesystem::is_empty(r.directory))
                throw std::runtime_error("create requires an empty experiment directory");
            if(!sim->create(r.seed))throw std::runtime_error("founding rejected");
        }else{
            const auto saved=disk.load(r.seed,r.cadence);
            if(!checkpoint::install(*sim,*saved))throw std::runtime_error("restore rejected");
        }
        if(sim->state().world.tick>r.target)
            throw std::runtime_error("target precedes committed checkpoint");
        // A previously committed capacity stop is not a successful completion.
        const auto initial_room=genesis::admission_headroom(sim->state().world);
        if(!initial_room.valid)throw std::runtime_error("invalid initial admission headroom");
        if(!initial_room.active_remaining||!initial_room.history_remaining){
            report(sim->state(),"capacity_stop");
            return 3;
        }
        if(sim->state().world.tick==r.target){
            report(sim->state(),"complete");
            return 0;
        }
        bool first=creating;
        // Bounded periodic state saves, not per-tick I/O. A restart may replay
        // uncommitted ticks; no observer histories are published by this tool.
        constexpr std::uint64_t interval=600;
        while(sim->state().world.tick<r.target){
            if(!sim->step(r.cadence))
                throw std::runtime_error("simulation step failed at "+std::to_string(sim->state().world.tick));
            const auto& state=sim->state();
            const auto room=genesis::admission_headroom(state.world);
            if(!room.valid)throw std::runtime_error("invalid admission headroom");
            const bool capped=!room.active_remaining||!room.history_remaining;
            if(capped||state.world.tick==r.target||state.world.tick%interval==0){
                disk.save(state,first);first=false;
                report(state,capped?"capacity_stop":state.world.tick==r.target?"complete":"checkpoint");
                if(capped)return 3;
            }
        }
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"LAB FULL REPLAY FAILED "<<e.what()<<'\n';
        return 1;
    }
}
