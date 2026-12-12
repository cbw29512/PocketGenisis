// Controlled actual full engine ticks; not a long simulation or balance run.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_LAB_FAT_EVIDENCE_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_fat_runtime_journal.hpp"
#include <fstream>
#include <iostream>
using namespace genesis;
namespace full=genesis::lab::full_engine;
namespace archive=storage::lab_full_archive_checkpoint;
namespace device=storage::lab_full_device;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(const F& f,const char* why){
    try{f();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
struct Directory{
    std::string path="/tmp/pg-fat-journal-XXXXXX";
    bool owned{true};
    explicit Directory(const char* output=nullptr){
        if(output){
            path=output;owned=false;
            if(!std::filesystem::is_directory(path)||!std::filesystem::is_empty(path))
                throw std::runtime_error("export requires empty fixture directory");
        }else if(!::mkdtemp(path.data()))throw std::runtime_error("fixture directory");
    }
    ~Directory(){if(owned){std::error_code e;std::filesystem::remove_all(path,e);}}
};
int main(int argc,char** argv){
    try{
        // Simulate a small VFS handle budget. The full existing writer opens
        // more than fifty sources; the FAT candidate must not hold them all.
        rlimit old{};check(!::getrlimit(RLIMIT_NOFILE,&old),"get descriptor bound");
        rlimit limited=old;limited.rlim_cur=std::min<rlim_t>(old.rlim_cur,12);
        check(!::setrlimit(RLIMIT_NOFILE,&limited),"set descriptor bound");
        if(argc>2)throw std::runtime_error("usage: journal-test [empty-export-directory]");
        Directory folder(argc==2?argv[1]:nullptr);
        constexpr std::uint64_t seed=47,cadence=43200;
        storage::world_identity::Uuid entropy{};entropy[0]=42;
        const auto id=storage::world_identity::make(entropy,1,false);
        full::FatRuntimeJournal runtime(folder.path,id,seed,cadence,[]{return UINT64_C(1)<<33;});
        runtime.create_manifest();
        {
            auto sim=std::make_unique<integrated::Simulation>();
            check(sim->create(seed)&&sim->configure_cadence(cadence),"create actual unified origin");
            if(argc==2){
                // Controlled near-death origin for the observer fixture.
                // The real integrated survival/mortality owner decides the
                // outcome; no fabricated death row or archive is injected.
                auto state=std::make_unique<integrated::State>(sim->state());
                auto& pixel=state->world.descendants[0];
                check(pixel.id==3,"controlled observer Pixel identity");
                pixel.health=1;pixel.hunger=100;pixel.thirst=100;
                pixel.food_exposure=deprivation::food_threshold-1;
                pixel.water_exposure=deprivation::water_threshold-1;
                sim=std::make_unique<integrated::Simulation>();
                check(sim->restore(*state,{}),"controlled deprivation origin invalid");
            }
            auto index=runtime.history_index(sim->state());
            check(runtime.create(sim->state(),index).generation==1,"create journal origin");
        }
        for(std::uint64_t start:{0,3}){
            if(start==3){
                // Interrupted, uncommitted segment data never becomes
                // part of the checkpoint-visible lifetime prefix.
                const auto pending=std::filesystem::path(folder.path)/"segments/segment-3-6-0.attempt";
                check(std::filesystem::create_directory(pending),"create interruption fixture");
                std::ofstream(pending/"partial.csv")<<"partial";
                std::ofstream(pending/"segment.meta")<<"torn incomplete metadata";
            }
            auto loaded=runtime.load();
            check(loaded.snapshot->context.tick==start&&loaded.journal&&
                  loaded.journal->count==start/3,"restore committed journal");
            auto sim=std::make_unique<integrated::Simulation>();
            check(archive::install(*sim,*loaded.snapshot,loaded.history),"install actual full profile");
            auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
            runtime.recover_retirement(sim,loaded,lineage);
            loaded.snapshot.reset();
            full::LifetimeEvidence lifetime(sim->state().world,loaded.history,folder.path);
            auto result=runtime.run_and_commit(sim,loaded.history,lineage,start+3,start+3,lifetime);
            check(result.end_tick==start+3,"actual journal did not advance");
        }
        {
            const auto loaded=runtime.load();
            const auto ledger=full::run_storage::reconcile_segments_checked(
                std::filesystem::path(folder.path)/"segments",6,seed,loaded.snapshot->context.seed,cadence,
                [](const full::run_storage::Ledger&){},true);
            check(loaded.generation==(argc==2?4u:3u)&&ledger.committed.size()==2&&loaded.journal&&
                  loaded.journal->count==2,"two exact committed ranges");
            if(argc==2)check(loaded.history.count()==1&&loaded.history.find(3),"actual observer death not retired");
            device::DeviceArchiveCheckpoint old_adapter(folder.path,id,[]{return UINT64_C(1)<<33;});
            rejects([&]{(void)old_adapter.load(seed,cadence);},"legacy reader bypassed journal commitment");
            check(full::run_storage::fat_abandoned(std::filesystem::path(folder.path)/
                  "segments/segment-3-6-0.attempt"),"future attempt not isolated");
            check(std::filesystem::is_regular_file(std::filesystem::path(folder.path)/
                  "segments/segment-3-6-0.attempt/partial.csv"),"abandoned attempt destroyed");
        }
        const auto first=std::filesystem::path(folder.path)/"segments/segment-0-3-0.attempt";
        const auto file=first/"seed-47.pixels.csv";
        {
            std::ifstream in(file);std::string row;unsigned creations=0;
            while(std::getline(in,row))creations+=row.find(",creation,")!=std::string::npos;
            check(creations==20,"actual Genesis receipts missing or duplicated");
        }
        const auto second=std::filesystem::path(folder.path)/"segments/segment-3-6-1.attempt";
        {
            std::ifstream in(second/"seed-47.pixels.csv");std::string row;
            check(bool(in),"missing reopened source");
            while(std::getline(in,row))check(row.find(",creation,")==std::string::npos,"Genesis duplicated on resume");
        }
        for(const auto* source:{"seed-47.guardianship.csv","seed-47.residence.csv",
                                "seed-47.personality-events.csv","seed-47.events.csv"}){
            check(std::filesystem::file_size(first/source)>0&&
                  std::filesystem::file_size(second/source)>0,"source header missing");
        }
        if(argc==2){
            // Keep an actual uncommitted attempt. The external read-only
            // observer must not write an abandonment marker to this copy.
            const auto future=std::filesystem::path(folder.path)/"segments/segment-6-9-0.attempt";
            check(std::filesystem::create_directory(future),"export future attempt");
            std::ofstream(future/"partial.csv")<<"incomplete";
            check(!::setrlimit(RLIMIT_NOFILE,&old),"restore descriptor bound");
            return 0;
        }
        // A torn quarantine marker must never be interpreted as a valid
        // abandonment, nor may recovery overwrite it or the prior slot.
        const auto torn=std::filesystem::path(folder.path)/"segments/segment-6-8-0.attempt";
        check(std::filesystem::create_directory(torn),"create torn marker fixture");
        {std::ofstream(torn/full::run_storage::abandoned_marker)<<"PGJA";}
        rejects([&]{(void)runtime.load();},"torn abandonment silently accepted");
        check(std::filesystem::file_size(torn/full::run_storage::abandoned_marker)==4,
              "torn marker overwritten");
        std::filesystem::remove_all(torn); // test-only fixture cleanup
        // A committed file change of the same length cannot disappear on
        // resume. Refuse before the actual checkpoint is advanced.
        {
            std::fstream out(file,std::ios::in|std::ios::out|std::ios::binary);
            out.put('X');out.flush();check(bool(out),"mutate controlled receipt");
        }
        rejects([&]{(void)runtime.load();},"tampered committed source admitted");
        // Regenerate an otherwise self-consistent manifest for the changed
        // receipt. The previous implementation accepted this substitution.
        const auto meta=full::run_storage::read_meta(first/"segment.meta");
        const auto rewritten=full::run_storage::segment_meta(seed,seed,cadence,0,3,
            full::run_storage::field(meta,"peak"),meta.at("status"),first);
        full::run_storage::write_atomic(first/"segment.meta",rewritten);
        check(full::run_storage::reconcile_segments_checked(std::filesystem::path(folder.path)/"segments",
            6,seed,seed,cadence,[](const full::run_storage::Ledger&){},true).committed.size()==2,"substitution fixture is not self-consistent");
        rejects([&]{(void)runtime.load();},"rewritten manifest bypassed checkpoint commitment");
        // A corrupt prefix must not trigger even orphan quarantine.
        const auto pending=std::filesystem::path(folder.path)/"segments/segment-6-9-0.attempt";
        check(std::filesystem::create_directory(pending),"create future attempt fixture");
        rejects([&]{(void)runtime.load();},"rewritten prefix accepted with future attempt");
        check(std::filesystem::is_directory(pending)&&!full::run_storage::fat_abandoned(pending),
              "invalid prefix mutated future attempt");
        check(!::setrlimit(RLIMIT_NOFILE,&old),"restore descriptor bound");
        const auto immutable=std::filesystem::path(folder.path)/"fixture.meta";
        full::run_storage::fat_immutable_text(immutable,"exact");
        full::run_storage::fat_immutable_text(immutable,"exact");
        rejects([&]{full::run_storage::fat_immutable_text(immutable,"other");},
                "immutable FAT metadata overwritten");
        // Refuse overwriting an existing source and changed file extents.
        const auto scratch=folder.path+"/stream.csv";
        {
            genesis::lab::EvidenceFile output(scratch);output.exceptions(std::ios::badbit|std::ios::failbit);
            output<<std::string(1000,'a');output.flush();
            {std::ofstream other(scratch,std::ios::app);other<<'x';}
            rejects([&]{output<<'b';output.flush();},"changed extent admitted");
        }
        rejects([&]{genesis::lab::EvidenceFile duplicate(scratch);
                    duplicate.exceptions(std::ios::badbit|std::ios::failbit);},"existing source overwritten");
        std::cout<<"PASS full runtime FAT candidate, actual evidence, bounded handles, restart and corruption refusal\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
