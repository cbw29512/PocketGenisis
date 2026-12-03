#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_host_checkpoint.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace genesis;
namespace c=genesis::storage::lab_full_checkpoint;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
struct Directory {
    std::string path="/tmp/pg-full-host-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw storage::io_error("create test directory");}
    ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
int main(){
    try{
        Directory dir;
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(47),"fixture founding rejected");
        for(unsigned i=0;i<120;++i)check(sim->step(60),"fixture tick failed");
        const auto initial=c::encode(sim->state());
        {
            c::HostCheckpoint disk(dir.path);
            rejects([&]{c::HostCheckpoint second(dir.path);},"concurrent writer accepted");
            rejects([&]{(void)disk.load(47,60);},"missing state accepted");
            rejects([&]{disk.save(sim->state());},"implicit creation accepted");
            disk.save(sim->state(),true);
            disk.save(sim->state()); // idempotent
            rejects([&]{(void)disk.load_previous(47,60);},"first save fabricated a backup");
            rejects([&]{(void)disk.load(48,60);},"foreign requested seed accepted");
            rejects([&]{(void)disk.load(47,61);},"different cadence accepted");
        }
        auto resumed=std::make_unique<integrated::Simulation>();
        {
            c::HostCheckpoint disk(dir.path);
            auto saved=disk.load(47,60);
            check(c::install(*resumed,*saved),"disk snapshot restore rejected");
            check(c::encode(resumed->state())==initial,"disk state differs");
            for(unsigned i=0;i<120;++i){
                check(sim->step(60),"uninterrupted tick failed");
                check(resumed->step(60),"resumed tick failed");
            }
            check(c::encode(resumed->state())==c::encode(sim->state()),"disk resume diverged");
            disk.save(resumed->state());
            check(c::encode(*disk.load_previous(47,60)->state)==initial,
                  "previous checkpoint did not preserve the first committed tick");
            rejects([&]{(void)disk.load_previous(48,60);},"foreign recovery seed accepted");
            rejects([&]{disk.save(*saved->state);},"backward checkpoint accepted");
        }
        {
            c::HostCheckpoint disk(dir.path);
            check(c::encode(*disk.load(47,60)->state)==c::encode(sim->state()),
                  "latest persisted state differs");
            const auto path=dir.path+"/full-world.pglf";
            {std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<"torn data";}
            rejects([&]{(void)disk.load(47,60);},"corrupt disk state accepted");
            rejects([&]{disk.save(sim->state(),true);},"corrupt disk state overwritten");
            std::ifstream in(path,std::ios::binary);
            std::string value;std::getline(in,value);
            check(value=="torn data","failed recovery modified existing evidence");
            check(c::encode(*disk.load_previous(47,60)->state)==initial,
                  "corrupt primary prevented explicit previous-state recovery");
            in.close();
            std::filesystem::remove(path);
            rejects([&]{disk.save(sim->state(),true);},
                    "missing primary silently replaced a recoverable world");
            // Explicitly restore to a new directory. Never rewrite the source
            // evidence or silently continue from a rolled-back tick.
            Directory recovery_dir;
            c::HostCheckpoint recovery(recovery_dir.path);
            const auto previous=disk.load_previous(47,60);
            recovery.save(*previous->state,true);
            check(c::encode(*recovery.load(47,60)->state)==initial,
                  "explicit recovery into a new experiment diverged");
            check(!std::filesystem::exists(path),"recovery rewrote source primary");
        }
        std::cout<<"PASS full-engine checked atomic file publication and disk replay\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL full-engine host checkpoint: "<<e.what()<<'\n';
        return 1;
    }
}
