#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_host_archive_checkpoint.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace genesis;
namespace archive=storage::lab_full_archive_checkpoint;
namespace history=storage::lab_full_history;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}
template<class Fn> static void rejects(const Fn& fn,const char* message) {
    try{fn();}catch(const std::exception&){return;}
    throw std::runtime_error(message);
}
struct Directory {
    std::string path="/tmp/pg-full-archive-checkpoint-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
};

int main() {
    try {
        constexpr std::uint64_t seed=47,cadence=60;
        Directory directory;
        archive::HostArchiveCheckpoint disk(directory.path);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed),"full archive fixture founding failed");
        check(sim->configure_cadence(cadence),"full archive fixture cadence failed");
        auto index=history::DiskIndex::load(directory.path,sim->state().world.seed,0,
            sim->state().world.next_citizen_id,archive::profile_identity());
        auto lineage=storage::ReplayLineage::build(sim->state().world,index);
        disk.save(sim->state(),index,true);

        auto loaded=disk.load(seed,cadence);
        check(loaded.snapshot&&loaded.history.count()==0&&!loaded.pending,
              "tick-zero external archive checkpoint did not load");
        auto resumed=std::make_unique<integrated::Simulation>();
        check(archive::install(*resumed,*loaded.snapshot,loaded.history),
              "external archive checkpoint restore failed");
        auto resumed_lineage=storage::ReplayLineage::build_verified(resumed->state().world,loaded.history);
        check(resumed->step_with_population(cadence,resumed_lineage),
              "restored external-history simulation could not advance");
        check(integrated::valid_with_population(resumed->state(),resumed_lineage),
              "restored external-history simulation failed boundary validation");
        disk.save(resumed->state(),loaded.history);

        auto repeated=disk.load(seed,cadence);
        check(repeated.snapshot->context.tick==1&&repeated.history.count()==0,
              "external archive checkpoint did not preserve the advanced tick");
        disk.save(*repeated.snapshot->state,repeated.history);
        rejects([&]{(void)disk.load(seed+1,cadence);},
                "foreign requested seed accepted by external archive checkpoint");
        rejects([&]{(void)disk.load(seed,cadence+1);},
                "foreign cadence accepted by external archive checkpoint");

        const auto stored=storage::read_file(directory.path+"/full-world.pglf",
                                              storage::lab_full_checkpoint::limit);
        check(!stored.missing&&!stored.bytes.empty(),"external archive checkpoint file missing");
        auto damaged=stored.bytes;damaged.back()^=1;
        rejects([&]{(void)archive::inspect(damaged);},
                "corrupt external archive checkpoint CRC accepted");
        namespace budget=storage::lab_full_checkpoint;
        const auto header=archive::inspect(stored.bytes);
        check(header.payload_offset+4==budget::archive_envelope_bytes,
              "archive header budget disagrees with actual wire format");
        damaged=stored.bytes;
        constexpr auto first_length=budget::archive_envelope_bytes-4-4*budget::component_count;
        storage::Writer length;
        length.field(static_cast<std::uint32_t>(budget::component_limits[0]+1));
        std::copy(length.bytes.begin(),length.bytes.end(),damaged.begin()+first_length);
        storage::Writer checksum;checksum.field(storage::crc32(damaged,damaged.size()-4));
        std::copy(checksum.bytes.begin(),checksum.bytes.end(),damaged.end()-4);
        rejects([&]{(void)archive::inspect(damaged);},
                "oversized archive component declaration accepted");
        std::cout<<"PASS external-history checkpoint create, restore, step, repeat and identity checks\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL full archive checkpoint: "<<error.what()<<'\n';
        return 1;
    }
}
