// Exact full-profile codecs, disposable FAT VFS paths, and real disk history.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_fat_slots.hpp"
#include "../storage/lab_full_history_index.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace genesis;
namespace device=storage::lab_full_device;
namespace archive=storage::lab_full_archive_checkpoint;
namespace history=storage::lab_full_history;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(const F& f,const char* why){
    try{f();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
struct Directory {
    std::string path="/tmp/pg-full-device-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code e;std::filesystem::remove_all(path,e);}
};
int main(){
    try{
        constexpr std::uint64_t seed=47,cadence=43200;
        Directory folder;device::FatSlots slots(folder.path);
        storage::world_identity::Uuid entropy{};entropy[0]=42;
        const auto id=storage::world_identity::make(entropy,1,false);
        const auto official=storage::world_identity::make(entropy,1,true);
        entropy[0]=43;const auto foreign=storage::world_identity::make(entropy,1,false);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"real unified world setup");
        auto index=history::DiskIndex::load(folder.path,sim->state().world.seed,0,
            sim->state().world.next_citizen_id,archive::profile_identity());
        auto factory=[&](const archive::Header& h){
            return history::DiskIndex::load(folder.path,h.context.seed,h.history.count,
                                            h.history.next_id,archive::profile_identity());
        };
        rejects([&]{slots.create_manifest(official);},"official device world admitted");
        rejects([&]{device::save(slots,id,sim->state(),index,true);},"missing identity accepted");
        {std::ofstream stale(folder.path+"/lab-history-0.pglh");stale<<"orphan";}
        rejects([&]{slots.create_manifest(id);},"orphan history erased by new identity");
        std::filesystem::remove(folder.path+"/lab-history-0.pglh");
        slots.create_manifest(id);
        rejects([&]{slots.create_manifest(id);},"manifest overwritten");
        rejects([&]{device::save(slots,id,sim->state(),index);},"implicit genesis accepted");
        const auto first=device::save(slots,id,sim->state(),index,true);
        check(first.generation==1&&first.slot==0,"first device slot");
        auto repeated=device::save(slots,id,sim->state(),index);
        check(repeated.generation==1&&repeated.slot==0,"exact repeat rewrote checkpoint");
        {
            auto loaded=device::load(slots,id,seed,cadence,factory);
            check(loaded.snapshot->context.tick==0&&loaded.generation==1,"initial restore");
            auto resumed=std::make_unique<integrated::Simulation>();
            check(archive::install(*resumed,*loaded.snapshot,loaded.history),"restore real full profile");
            auto lineage=storage::ReplayLineage::build_verified(resumed->state().world,loaded.history);
            loaded.snapshot.reset();
            check(resumed->step_with_population(cadence,lineage),"real device candidate step");
            const auto second=device::save(slots,id,resumed->state(),loaded.history);
            check(second.generation==2&&second.slot==1,"alternating full device save");
        }
        rejects([&]{device::load(slots,foreign,seed,cadence,factory);},"foreign manifest accepted");
        rejects([&]{device::load(slots,id,seed+1,cadence,factory);},"foreign seed accepted");
        rejects([&]{device::load(slots,id,seed,cadence+1,factory);},"foreign cadence accepted");
        rejects([&]{device::save(slots,id,sim->state(),index);},"checkpoint rewind accepted");
        {
            const auto current=device::load(slots,id,seed,cadence,factory);
            check(current.generation==2&&!current.degraded&&current.snapshot->context.tick==1,
                  "latest full device checkpoint not restored");
        }
        // An intact outer envelope from another world never falls back.
        auto b=slots.read(1).bytes;
        auto wrong=archive::encode(sim->state(),index);device::wrap(wrong,foreign,2);
        slots.publish(1,wrong);
        rejects([&]{device::load(slots,id,seed,cadence,factory);},"foreign slot ignored");
        slots.publish(1,b);
        // Failure to obtain the selected committed archive must not roll back.
        rejects([&]{device::load(slots,id,seed,cadence,[](const archive::Header&)->history::DiskIndex{
            throw std::runtime_error("archive unavailable");
        });},"missing committed archive silently ignored");
        // A valid checksum on an unknown format is a migration requirement,
        // not a corrupt-slot fallback.
        auto migration=b;migration[migration.size()-device::footer+4]^=1;
        storage::Writer checksum;checksum.field(storage::crc32(migration,migration.size()-4));
        std::copy(checksum.bytes.begin(),checksum.bytes.end(),migration.end()-4);
        slots.publish(1,migration);
        rejects([&]{device::load(slots,id,seed,cadence,factory);},"unsupported slot ignored");
        b.back()^=1;slots.publish(1,b);
        {
            const auto degraded=device::load(slots,id,seed,cadence,factory);
            check(degraded.generation==1&&degraded.degraded&&degraded.slot==0,"torn inactive write not recovered");
        }
        rejects([&]{device::save(slots,id,sim->state(),index,true);},"existing degraded world overwritten");
        std::cout<<"PASS full-profile FAT slot identity, exact codec restart, alternating publication and refusal\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
