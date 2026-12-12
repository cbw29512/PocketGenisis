// Host-only, read-only observer of a disconnected disposable full-profile
// copy. Compile with the exact source revision and profile of its writer.
#include "lab_full_profile.hpp"
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Full-profile disposable observer requires the unified profile"
#endif
#include "lab_full_journal_commitment.hpp"
#include "../storage/lab_full_fat_history.hpp"
#include <filesystem>
#include <iomanip>
#include <iostream>

namespace g=genesis;
namespace device=g::storage::lab_full_device;
namespace archive=g::storage::lab_full_archive_checkpoint;
namespace run=g::lab::full_engine::run_storage;
namespace fs=std::filesystem;
static std::string uuid(const g::storage::world_identity::Identity& identity){
    std::string result;
    for(auto b:identity.uuid){result+="0123456789abcdef"[b>>4];result+="0123456789abcdef"[b&15];}
    return result;
}
static void string(std::ostream& out,const std::string& value){
    for(unsigned char c:value)if(c<32||c>126)throw std::runtime_error("unsupported observation text");
    out<<std::quoted(value);
}
static bool within(const fs::path& parent,const fs::path& child){
    auto a=parent.begin(),b=child.begin();
    for(;a!=parent.end()&&b!=child.end();++a,++b)if(*a!=*b)return false;
    return a==parent.end();
}
int main(int argc,char** argv){
    try{
        if(argc!=7)throw std::runtime_error("usage: observer-full-fat-history COPY UUID_HEX SEED CADENCE EXTERNAL_SCRATCH PIXEL_ID");
        const auto directory=fs::canonical(argv[1]),scratch=fs::canonical(argv[5]);
        if(!fs::is_directory(directory)||!fs::is_directory(scratch)||
           within(directory,scratch)||!fs::is_empty(scratch))
            throw std::runtime_error("observation requires empty external scratch");
        const auto seed=run::number(argv[3],"requested seed"),cadence=run::number(argv[4],"cadence");
        const auto ident=run::number(argv[6],"Pixel id");
        if(!fs::is_directory(fs::symlink_status(directory/"segments")))
            throw std::runtime_error("native segments directory is not regular");
        for(const auto& entry:fs::directory_iterator(directory)){
            const auto name=entry.path().filename().string();
            if(name=="full-identity.pgim"||name=="full-world-a.pgfd"||name=="full-world-b.pgfd"||
               name.rfind("lab-history-",0)==0){
                if(!fs::is_regular_file(entry.symlink_status()))
                    throw std::runtime_error("native checkpoint/archive source is not regular");
            }
        }
        g::storage::FatFiles files(directory.string());
        const auto manifest=files.read_path((directory/"full-identity.pgim").string(),g::storage::identity_manifest::size);
        const auto decoded=g::storage::identity_manifest::decode(manifest.bytes);
        if(manifest.missing||!decoded.valid||decoded.identity.official||uuid(decoded.identity)!=argv[2])
            throw std::runtime_error("disposable world identity mismatch");
        const auto id=decoded.identity;
        device::FatSlots slots(directory.string());
        const auto before=device::scan(slots,id,true).newest;
        auto selected=device::load(slots,id,seed,cadence,[&](const archive::Header& h){
            return device::FatHistoryIndex::load(device::FatHistoryBackend(directory.string(),id,
                [&](){return fs::space(scratch).available;},scratch.string()),
                h.context.seed,h.history.count,h.history.next_id,archive::profile_identity());
        },true);
        if(selected.degraded||!selected.journal||selected.generation!=before.generation||
           !selected.snapshot->context.tick)
            throw std::runtime_error("no non-degraded committed positive-tick journal");
        // Validate even a pending retirement against the resident checkpoint;
        // it is not published or retired by this read-only observer.
        (void)device::FatHistoryFiles(directory.string(),id).pending(*selected.snapshot);
        const auto& snap=*selected.snapshot;
        const auto verified=run::verify_fat_journal(directory/"segments",snap.context.tick,
            seed,snap.context.seed,cadence,id,snap.context.tick,*selected.journal,false);
        auto raw=slots.read(selected.slot);
        std::uint64_t digest=device::journal_origin;
        for(auto byte:raw.bytes){digest^=byte;digest*=1099511628211ULL;}
        const auto checked=device::unwrap(raw,id,selected.slot,true);
        if(!checked.valid||checked.generation!=before.generation||checked.wire_crc!=before.wire_crc||
           checked.journal!=selected.journal)
            throw std::runtime_error("observed slot changed");
        const auto after=device::scan(slots,id,true);
        if(after.degraded||after.newest.generation!=before.generation||after.newest.wire_crc!=before.wire_crc)
            throw std::runtime_error("checkpoint changed during observation");
        // Existing run metadata comes from the exact compiled profile and
        // source_revision already verified in every committed segment.
        std::ostringstream out;out<<"{\"world_id\":\""<<uuid(id)<<"\",\"info\":{";
        std::istringstream metadata(run::run_meta(seed,snap.context.seed,cadence));
        std::string line;bool first=true;
        while(std::getline(metadata,line)){
            const auto at=line.find('=');
            if(at==std::string::npos||!at)throw std::runtime_error("invalid compiled run metadata");
            if(!first)out<<',';
            first=false;
            string(out,line.substr(0,at));out<<':';string(out,line.substr(at+1));
        }
        const auto& h=snap.history;
        const auto& world=snap.state->world;
        g::storage::ResidentDeaths resident{};
        if(!ident||ident>=world.next_citizen_id||!resident.build(world))
            throw std::runtime_error("Pixel absent from admitted checkpoint");
        const g::Citizen* person=g::live_citizen(world,ident);
        const g::DeathRecord* death=nullptr;
        if(!person){
            death=resident.find(world,ident);
            if(!death)death=selected.history.find(ident);
            if(death)person=&death->citizen;
        }
        if(!person||person->id!=ident)throw std::runtime_error("admitted Pixel identity missing");
        out<<"},\"observed\":{\"pixel_id\":\""<<ident
           <<"\",\"parent1\":\""<<person->parent1<<"\",\"parent2\":\""<<person->parent2
           <<"\",\"birth_tick\":\""<<person->birth_tick<<"\",\"last_observed_tick\":"
           <<(death?death->death_tick:world.tick)<<",\"death_tick\":";
        if(death)out<<death->death_tick;else out<<"null";
        out<<",\"death_cause_code\":";
        if(death)out<<unsigned(death->cause);else out<<"null";
        out<<",\"death_event_id\":";
        if(death&&death->event_id)out<<'"'<<death->event_id<<'"';else out<<"null";
        out<<",\"death_event_kind\":";
        if(death&&death->event_id)string(out,g::death_event_name(death->event_kind));else out<<"null";
        out<<"},\"checkpoint\":{\"tick\":"<<snap.context.tick
           <<",\"accepted_seed\":\""<<snap.context.seed<<"\",\"requested_seed\":\""<<seed
           <<"\",\"profile_identity\":\""<<archive::profile_identity()
           <<"\",\"source_revision\":";string(out,run::source_revision());
        out<<",\"external_deaths\":\""<<h.count<<"\",\"external_history_fingerprint\":\""<<h.fingerprint
           <<"\",\"resident_deaths\":\""<<h.archive<<"\",\"living_mortals\":"<<h.descendants
           <<",\"map_width\":"<<g::width<<",\"map_height\":"<<g::height
           <<",\"active_capacity\":"<<g::descendant_capacity<<",\"next_pixel_id\":\""<<h.next_id
           <<"\",\"checkpoint_generation\":\""<<selected.generation<<"\",\"digest\":\""<<digest
           <<"\",\"journal_count\":\""<<selected.journal->count<<"\",\"journal_fingerprint\":\""
           <<selected.journal->fingerprint<<"\",\"unified_history\":true,\"external_death_causes\":[";
        first=true;for(auto count:h.causes){if(!first)out<<',';
            first=false;out<<'"'<<count<<'"';}
        out<<"],\"scope\":\"verified_disposable_pgfd_journal\"},\"segments\":[";
        first=true;for(const auto& segment:verified.ledger.committed){
            if(!first)out<<',';
            first=false;
            out<<'['<<segment.start<<','<<segment.end<<',';string(out,segment.path.filename().string());out<<']';
        }
        out<<"]}\n";std::cout<<out.str();
        if(!std::cout)throw std::runtime_error("observation output failed");
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAT history observation refused: "<<e.what()<<'\n';return 1;}
}
