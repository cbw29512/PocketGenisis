// Operator-controlled, disposable full-profile FAT VFS runner.
// Never build this into the official firmware startup path.
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "The disposable FAT runtime needs the exact unified profile"
#endif
#define PG_LAB_FAT_EVIDENCE_EXPERIMENT
#include "lab_full_fat_runtime_journal.hpp"
#include "lab_horizon.hpp"
#include <sys/file.h>
#include <iostream>

namespace fs=std::filesystem;
namespace g=genesis;
namespace full=g::lab::full_engine;
namespace run=full::run_storage;
namespace archive=g::storage::lab_full_archive_checkpoint;
namespace identity=g::storage::world_identity;

// Serialize cooperating host invocations for the whole transaction. The
// lock is on the existing directory, never a file inside the journal.
struct DirectoryLock {
    int fd{-1};
    explicit DirectoryLock(const fs::path& path){
        fd=::open(path.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
        if(fd<0)throw std::runtime_error("open disposable directory for lock");
        if(::flock(fd,LOCK_EX|LOCK_NB)!=0){::close(fd);fd=-1;
            throw std::runtime_error("disposable directory already in use");}
    }
    DirectoryLock(const DirectoryLock&)=delete;
    ~DirectoryLock(){if(fd>=0)::close(fd);}
};
static identity::Identity disposable(const std::string& hex,std::uint64_t created){
    if(hex.size()!=32||!created)throw std::runtime_error("explicit independent UUID and creation time required");
    identity::Identity result{};result.created_unix_seconds=created;
    auto nibble=[](char ch)->unsigned {
        if(ch>='0'&&ch<='9')return unsigned(ch-'0');
        if(ch>='a'&&ch<='f')return unsigned(ch-'a'+10);
        throw std::runtime_error("UUID must be canonical lowercase hexadecimal");
    };
    for(std::size_t i=0;i<result.uuid.size();++i)
        result.uuid[i]=static_cast<std::uint8_t>((nibble(hex[2*i])<<4)|nibble(hex[2*i+1]));
    if(!identity::valid(result))throw std::runtime_error("invalid disposable UUIDv4");
    return result;
}
int main(int argc,char** argv){
    try{
        const std::string action=argc>1?argv[1]:"";
        if((action=="create"&&argc!=7)||(action=="advance"&&argc!=8)||
           (action!="create"&&action!="advance"))
            throw std::runtime_error("usage: lab-full-fat-engine create DIR UUID_HEX CREATION_UNIX SEED CADENCE | advance DIR UUID_HEX CREATION_UNIX SEED CADENCE TARGET_TICK");
        if(!fs::is_directory(fs::symlink_status(argv[2])))
            throw std::runtime_error("requires preexisting dedicated non-symlink directory");
        const auto directory=fs::canonical(argv[2]);
        const auto id=disposable(argv[3],run::number(argv[4],"creation time"));
        const auto seed=run::number(argv[5],"seed"),cadence=run::number(argv[6],"cadence");
        if(!cadence)throw std::runtime_error("zero cadence");
        DirectoryLock lock(directory);
        full::FatRuntimeJournal runtime(directory.string(),id,seed,cadence,
            [&](){return fs::space(directory).available;});
        if(action=="create"){
            // Found and validate in RAM before publishing any manifest.
            auto sim=std::make_unique<g::integrated::Simulation>();
            if(!sim->create(seed)||!sim->configure_cadence(cadence))
                throw std::runtime_error("disposable origin rejected");
            runtime.create_manifest();
            auto index=runtime.history_index(sim->state());
            runtime.create(sim->state(),index);
        }else{
            const auto target=run::number(argv[7],"target tick");
            if(!g::lab::horizon_valid(target,false))throw std::runtime_error("target outside bounded horizon");
            // The prefix is verified by the real adapter before any step.
            auto loaded=runtime.load(false);
            const auto start=loaded.snapshot->context.tick;
            if(target<=start||target-start>g::ticks_per_year-start%g::ticks_per_year)
                throw std::runtime_error("advance requires explicit forward target within one annual segment");
            auto sim=std::make_unique<g::integrated::Simulation>();
            if(!archive::install(*sim,*loaded.snapshot,loaded.history))
                throw std::runtime_error("disposable full checkpoint installation refused");
            auto lineage=g::storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
            runtime.recover_retirement(sim,loaded,lineage);
            loaded.snapshot.reset();
            const auto room=g::admission_headroom(sim->state().world);
            if(!room.valid||!room.active_remaining||!room.history_remaining)
                throw std::runtime_error("no admitted population capacity");
            full::LifetimeEvidence lifetime(sim->state().world,loaded.history,directory.string());
            (void)runtime.run_and_commit(sim,loaded.history,lineage,target,target,lifetime);
        }
        // Re-read the actual durable generation, not the in-memory state.
        const auto verified=runtime.load(false);
        const auto tick=verified.snapshot->context.tick;
        std::cout<<"{\"scope\":\"disposable_fat_runtime\",\"tick\":"<<tick
                 <<",\"generation\":"<<verified.generation<<",\"journal_count\":"<<verified.journal->count
                 <<",\"external_deaths\":"<<verified.history.count()<<"}\n";
        if(!std::cout)throw std::runtime_error("status output failed");
        if(action=="advance"&&tick!=run::number(argv[7],"target tick"))return 3;
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAT runtime refused: "<<error.what()<<'\n';return 1;}
}
