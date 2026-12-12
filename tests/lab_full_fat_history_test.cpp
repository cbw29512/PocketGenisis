#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_fat_history.hpp"
#include "../tools/lab_full_archive_retirement_core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace genesis;
namespace device=storage::lab_full_device;
namespace archive=storage::lab_full_archive_checkpoint;
namespace history=storage::lab_full_history;
namespace engine=lab::full_engine;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(const F& f,const char* why){
    try{f();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
struct Directory {
    std::string path="/tmp/pg-fat-history-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code e;std::filesystem::remove_all(path,e);}
};
static void trial(bool journal){
        constexpr std::uint64_t seed=73,cadence=ticks_per_year;
        Directory folder;
        storage::world_identity::Uuid entropy{};entropy[0]=42;
        const auto id=storage::world_identity::make(entropy,1,false);
        const auto available=[&](){return std::filesystem::space(folder.path).available;};
        device::DeviceArchiveCheckpoint disk(folder.path,id,available,journal);
        // Codec-level fixture commitments only. Real receipt-byte
        // verification belongs to lab_full_fat_runtime_journal_test.
        const device::JournalPrefix prefix{1,UINT64_C(0xabcabc123)};
        const device::JournalPrefix next_prefix{2,UINT64_C(0xabcdcd123)};
        disk.create_manifest();
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"full unified Genesis setup");
        auto index=disk.history_index(sim->state().world.seed,0,sim->state().world.next_citizen_id);
        {
            Directory other;
            device::DeviceArchiveCheckpoint foreign(other.path,id,[&](){return std::filesystem::space(other.path).available;});
            foreign.create_manifest();
            auto other_index=foreign.history_index(sim->state().world.seed,0,sim->state().world.next_citizen_id);
            rejects([&]{disk.save(sim->state(),other_index,true);},"foreign index directory admitted");
        }
        check((journal?disk.save_with_journal(sim->state(),index,{},true):disk.save(sim->state(),index,true)).generation==1,"initial FAT save");
        check(sim->step(cadence),"actual integrated tick");
        auto state=std::make_unique<integrated::State>(sim->state());auto& w=state->world;
        // Controlled extinction of actual founder-created identities, mirroring
        // the existing Genesis retirement fixture; not a mortality-rate run.
        for(std::size_t i=0;i<w.descendant_count;++i){
            auto c=w.descendants[i];c.health=0;c.thirst=100;
            w.archive[w.archive_count++]={c,w.tick,DeathCause::dehydration};w.descendants[i]={};
        }
        w.descendant_count=0;state->knowledge.seen_archive=w.archive_count;
        check(garden::complete_integrated_tick(w,state->garden,valid_population),"controlled Genesis recovery");
        check(integrated::valid(*state)&&w.archive_count==20,"actual cohort retirement state");
        if(journal)rejects([&]{disk.save(*state,index);},"journal advancement bypassed");
        check((journal?disk.save_with_journal(*state,index,prefix):disk.save(*state,index)).generation==2,"resident checkpoint before retirement");
        if(journal)rejects([&]{disk.save_with_journal(*state,index,{1,prefix.fingerprint+1});},
                           "same-tick journal substitution admitted");
        const auto batch=engine::oldest_history_segment(*state,index);
        rejects([&]{index.append(batch);},"unpublished immutable segment admitted");
        auto wrong_seed=batch;++wrong_seed.seed;
        rejects([&]{disk.publish_history_segment(wrong_seed);},"foreign segment admitted before publication");
        disk.publish_history_segment(batch);
        disk.publish_history_segment(batch); // exact repeats safe
        auto altered=batch;altered.records.back().citizen.lifespan_years=71;
        rejects([&]{disk.publish_history_segment(altered);},"immutable segment overwrite accepted");
        auto loaded=disk.load(seed,cadence);
        check(loaded.generation==2&&loaded.history.count()==0&&loaded.pending&&
              loaded.pending->records.size()==20,"interrupted retirement not recovered");
        sim=std::make_unique<integrated::Simulation>();
        check(archive::install(*sim,*loaded.snapshot,loaded.history),"restore committed resident state");
        auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
        loaded.snapshot.reset();
        engine::finish_pending_retirement(sim,loaded.history,lineage,disk,*loaded.pending);
        check(sim->state().world.archive_count==0&&loaded.history.count()==20,"retirement not applied");
        auto current=disk.load(seed,cadence);
        check(current.generation==3&&!current.pending&&current.history.count()==20&&
              current.snapshot->state->world.archive_count==0&&current.history.find(3)&&
              current.history.find(22)&&!current.history.find(23),"retired archive lost on reopen");
        check(current.journal==(journal?std::optional<device::JournalPrefix>{prefix}:std::nullopt),
              "retirement changed the committed journal prefix");
        check(current.history.fingerprint()==loaded.history.fingerprint()&&
              current.history.causes()==loaded.history.causes(),"rebuilt prefix differs");
        check(current.history.matches_prefix(0,index.fingerprint(),index.causes()),"prior prefix lost");
        auto resumed=std::make_unique<integrated::Simulation>();
        check(archive::install(*resumed,*current.snapshot,current.history),"install retired FAT state");
        auto trusted=storage::ReplayLineage::build_verified(resumed->state().world,current.history);
        check(resumed->step_with_population(cadence,trusted),"retired archive state cannot advance");
        check((journal?disk.save_with_journal(resumed->state(),current.history,next_prefix):disk.save(resumed->state(),current.history)).generation==4,"continued FAT save");
        // No scratch-space admission on a replacement adapter with no space.
        device::DeviceArchiveCheckpoint full(folder.path,id,[](){return std::uint64_t(0);},journal);
        rejects([&]{(void)full.load(seed,cadence);},"scratch space exhaustion ignored");
        {std::ofstream corrupt(folder.path+"/lab-history-0.pglh",std::ios::binary|std::ios::app);corrupt<<'x';}
        rejects([&]{(void)disk.load(seed,cadence);},"corrupt committed segment accepted");
}
int main(){
    try{
        trial(false);trial(true);
        std::cout<<"PASS unified FAT immutable segment, pending retirement, v1/v2 prefix preservation and continuation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
