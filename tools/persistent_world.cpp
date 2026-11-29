// Isolated persistent experiment. Never opens an official world.
#include "../storage/host_integrated_archive.hpp"
#include "../core/admission_headroom.hpp"
#include <sys/file.h>
#include <iostream>
#include <string>
using namespace genesis;
namespace ia=storage::integrated_archive;

static std::uint64_t number(const char* value){
    const std::string s(value);
    if(s.empty()||s.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("expected unsigned integer");
    return std::stoull(s);
}
static storage::world_identity::Identity identity(const std::string& value){
    if(value.size()!=32||value.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)
        throw std::runtime_error("expected 32 hexadecimal UUID digits");
    storage::world_identity::Identity id{};
    for(std::size_t i=0;i<id.uuid.size();++i)
        id.uuid[i]=static_cast<std::uint8_t>(std::stoul(value.substr(i*2,2),nullptr,16));
    if(!storage::world_identity::valid(id))throw std::runtime_error("UUID must be version 4");
    return id;
}
static void report(const ia::HostState& state){
    const auto& w=state.data.simulation->state().world;
    std::cout<<"{\"generation\":"<<state.data.generation
             <<",\"tick\":"<<w.tick<<",\"accepted_seed\":"<<w.seed
             <<",\"living\":"<<w.descendant_count+2
             <<",\"births\":"<<w.next_citizen_id-3
             <<",\"deaths\":"<<state.data.prefix+w.archive_count
             <<",\"archived_deaths\":"<<state.data.prefix
             <<",\"resident_deaths\":"<<w.archive_count
             <<",\"pregnancies\":"<<w.pregnancy_count
             <<",\"read_only\":"<<(state.degraded?"true":"false")<<"}"<<std::endl;
    if(!std::cout)throw std::runtime_error("status output failed");
}
int main(int argc,char** argv){
    try{
        if(argc<4)throw std::runtime_error("usage: persistent-world create DIR UUID SEED | status DIR UUID | run DIR UUID TARGET_TICK CADENCE");
        const std::string command=argv[1],dir=argv[2];
        const auto id=identity(argv[3]);
        // Advisory directory lock serializes all invocations of this tool,
        // without creating an extra file that invalidates empty-dir creation.
        storage::Fd lock(::open(dir.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW));
        if(lock.value<0||::flock(lock.value,LOCK_EX|LOCK_NB)!=0)
            throw std::runtime_error("exclusive experiment directory lock unavailable");
        if(command=="create"&&argc==5){
            auto sim=std::make_unique<integrated::Simulation>();
            if(!sim->create(number(argv[4])))throw std::runtime_error("founding rejected");
            report(ia::create_host(dir,id,*sim));return 0;
        }
        if(command=="status"&&argc==4){report(ia::load_host(dir,id));return 0;}
        if(command!="run"||argc!=6)throw std::runtime_error("invalid command or arguments");
        const auto target=number(argv[4]),cadence=number(argv[5]);
        auto current=ia::load_host(dir,id);
        if(current.degraded||!cadence||target<current.data.simulation->state().world.tick)
            throw std::runtime_error("invalid run horizon or read-only world");
        report(current);
        while(current.data.simulation->state().world.tick<target){
            const auto& w=current.data.simulation->state().world;
            if(w.descendant_count+w.pregnancy_count>=descendant_capacity){
                std::cerr<<"ACTIVE_CAPACITY_STOP\n";return 3;
            }
            const auto ticks=std::min<std::uint64_t>(600,target-w.tick);
            current=ia::cycle_host(dir,id,ticks,cadence);
            if(current.data.simulation->state().world.tick%ticks_per_year==0||
               current.data.simulation->state().world.tick==target)report(current);
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<"PERSISTENT LAB FAILED "<<e.what()<<'\n';return 1;}
}
