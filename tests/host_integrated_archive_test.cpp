#include "../storage/host_integrated_archive.hpp"
#include <iostream>
#include <sstream>
#include "../tools/observer_checkpoint_history.hpp"

using namespace genesis;
namespace ia=storage::integrated_archive;
struct Temp {
    std::string dir;
    Temp(){
        std::string pattern="/tmp/pgia-XXXXXX";
        if(!::mkdtemp(pattern.data()))throw std::runtime_error("mkdtemp failed");
        dir=pattern;
    }
    ~Temp(){std::error_code error;std::filesystem::remove_all(dir,error);}
};
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class Fn> static void reject(const Fn& fn,const char* why){
    try{fn();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        Temp natural;
        storage::world_identity::Uuid entropy{};entropy[0]=42;
        const auto id=storage::world_identity::make(entropy,123,false);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(42),"world creation");
        auto created=ia::create_host(natural.dir,id,*sim);
        check(created.data.generation==1&&!created.degraded,"first durable generation");
        reject([&]{ia::create_host(natural.dir,id,*sim);},"overwrite refused");
        auto stepped=ia::cycle_host(natural.dir,id,120,60);
        check(stepped.data.generation==2&&stepped.data.simulation->state().world.tick==120,"durable advance");
        for(unsigned i=0;i<120;++i)check(sim->step(60),"ordinary reference tick");
        check(ia::encode(id,sim->state(),sim->observation(),*stepped.history,2)==stepped.committed,
              "uninterrupted and restored full-world state match");
        reject([&]{ia::cycle_host(natural.dir,id,120,60,{0});},"low storage must refuse");
        check(ia::load_host(natural.dir,id).committed==stepped.committed,"low storage preserves committed state");
        auto foreign=id;foreign.uuid[0]^=1;
        reject([&]{ia::load_host(natural.dir,foreign);},"foreign UUID must refuse");
        // Corrupt inactive/newer slot: older generation remains inspectable,
        // but no automatic writes may silently rewind committed history.
        storage::identified_checkpoint::HostSlots slots(natural.dir,true);
        auto damaged=stepped.committed;damaged.back()^=1;slots.publish(1,damaged);
        auto fallback=ia::load_host(natural.dir,id);
        check(fallback.degraded&&fallback.data.generation==1,"torn slot read-only fallback");
        reject([&]{ia::cycle_host(natural.dir,id,120,60);},"degraded writes refused");

        Temp retirement;
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& w=state->world;w.tick=25*ticks_per_year;
        // Explicit synthetic test state, not claimed naturally evolved.
        w.archive_count=64;w.next_citizen_id=68;w.descendant_count=1;
        for(std::size_t i=0;i<w.archive_count;++i){
            Citizen c{};c.id=i+3;c.parent1=1;c.parent2=2;c.birth_tick=1;
            c.health=0;c.thirst=100;
            w.archive[i]={c,20*ticks_per_year+100,DeathCause::dehydration};
        }
        auto& child=w.descendants[0];child.id=67;child.parent1=3;child.parent2=4;
        child.birth_tick=20*ticks_per_year;
        const auto empty=storage::DiskHistoryIndex::load(retirement.dir,w.seed,0,w.next_citizen_id);
        storage::identified_checkpoint::HostSlots fixture(retirement.dir,true);
        const auto initial=ia::encode(id,*state,{},empty,1);fixture.publish(0,initial);
        // Simulate interruption after the immutable segment is published but
        // BEFORE the replacement checkpoint is written.
        storage::HistorySegment batch{w.seed,0,{w.archive.begin(),w.archive.begin()+64}};
        storage::publish_segment(retirement.dir,batch);
        check(ia::load_host(retirement.dir,id).committed==initial,"pending segment not yet authoritative");
        auto retired=ia::cycle_host(retirement.dir,id,120,60);
        check(retired.data.generation==2&&retired.data.prefix==64,"pending retirement resumed");
        check(retired.data.simulation->state().world.archive_count==0,"resident memory released");
        check(retired.data.simulation->state().world.tick==w.tick,"retirement does not advance time");
        check(retired.history->find(3)&&retired.history->find(66),"retired identities preserved");
        // Actual archived parent records survive retirement and are projected
        // from the disk index, not from the now-empty resident death array.
        std::ostringstream after_projection;
        observer::checkpoint_history::write(after_projection,retired.data.simulation->state(),
            id,2,storage::integrated_checkpoint::rules,*retired.history,retirement.dir);
        check(after_projection.str().find("\"pixel_id\":\"3\"")!=std::string::npos&&
              after_projection.str().find("\"pixel_id\":\"66\"")!=std::string::npos&&
              after_projection.str().find("\"external_deaths\":\"64\"")!=std::string::npos&&
              after_projection.str().find("\"death_cause_code\":2")!=std::string::npos,
              "project actual retired identities and causes");
        check(ia::load_host(retirement.dir,id).committed==retired.committed,
              "history projection never mutates committed state");
        auto continued=ia::cycle_host(retirement.dir,id,120,60);
        check(continued.data.generation==3&&continued.data.prefix==64&&
              continued.data.simulation->state().world.tick==w.tick+120,"continue after retirement");
        std::filesystem::remove(storage::history_path(retirement.dir,0));
        reject([&]{ia::load_host(retirement.dir,id);},"missing committed history must fail closed");
        std::cout<<"PASS whole-world durable continuation, interrupted retirement and fail-closed recovery\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
