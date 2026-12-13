#pragma once
#include "lab_full_run_manifest.hpp"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace genesis::lab::full_engine::run_storage {
struct Segment {std::uint64_t start{},end{},peak{};fs::path path;};
struct Ledger {std::uint64_t peak{2};std::vector<Segment> committed;};
// FAT directories are exclusive attempts, not a claim that directory
// rename is atomic. A complete attempt has an immutable segment.meta;
// checkpoint commitment admits it. Future attempts are quarantined with
// an exclusive, read-back-verified marker, without deleting source data.
inline constexpr const char* abandoned_marker="abandoned.pgja";
struct AttemptRange {std::uint64_t start{},planned_end{},ordinal{};};
inline AttemptRange fat_attempt_range(const std::string& name){
    constexpr const char* prefix="segment-";
    constexpr const char* suffix=".attempt";
    if(name.size()<=16||name.compare(0,8,prefix)!=0||
       name.compare(name.size()-8,8,suffix)!=0)
        throw std::runtime_error("unknown FAT evidence attempt format");
    const auto body=name.substr(8,name.size()-16);
    const auto a=body.find('-'),b=a==std::string::npos?a:body.find('-',a+1);
    if(a==std::string::npos||b==std::string::npos)
        throw std::runtime_error("invalid FAT evidence attempt range");
    AttemptRange value{number(body.substr(0,a),"attempt start"),
        number(body.substr(a+1,b-a-1),"attempt end"),number(body.substr(b+1),"attempt ordinal")};
    if(value.planned_end<=value.start||
       name!="segment-"+std::to_string(value.start)+"-"+std::to_string(value.planned_end)+"-"+
             std::to_string(value.ordinal)+".attempt")
        throw std::runtime_error("noncanonical FAT evidence attempt range");
    return value;
}
inline std::string abandonment(const std::string& name){return "PGJA1\n"+name+"\n";}
inline bool fat_abandoned(const fs::path& path){
    const auto marker=path/abandoned_marker;
    const auto expected=abandonment(path.filename().string());
    storage::FatFiles files(path.string());
    const auto stored=files.read_path(marker.string(),expected.size());
    if(stored.missing)return false;
    if(stored.bytes!=storage::Bytes(expected.begin(),expected.end()))
        throw std::runtime_error("invalid FAT evidence abandonment marker");
    return true;
}
inline void fat_abandon(const fs::path& path){
    fat_immutable_text(path/abandoned_marker,abandonment(path.filename().string()));
}
inline fs::path new_fat_attempt(const fs::path& directory,std::uint64_t start,std::uint64_t end){
    if(end<=start)throw std::runtime_error("invalid FAT attempt range");
    // A bounded number of attempts per interval. Never reopen or overwrite
    // an old attempt even when its directory contains no manifest.
    for(unsigned ordinal=0;ordinal<1024;++ordinal){
        const auto path=directory/("segment-"+std::to_string(start)+"-"+std::to_string(end)+"-"+
                                   std::to_string(ordinal)+".attempt");
        if(::mkdir(path.c_str(),0700)==0)return path;
        if(errno!=EEXIST)throw storage::io_error("create FAT evidence attempt");
    }
    throw std::runtime_error("FAT evidence attempt limit requires explicit recovery");
}
template<class Verify> inline Ledger reconcile_segments_checked(const fs::path& directory,std::uint64_t checkpoint_tick,
        std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence,const Verify& verify,bool fat_attempts=false,bool quarantine=true){
    Ledger ledger;
    std::vector<fs::path> uncommitted;
    const auto laws=world_step::persistable_laws(cadence);
    for(const auto& entry:fs::directory_iterator(directory)){
        const auto status=entry.symlink_status();
        if(!fs::is_directory(status))throw std::runtime_error("unexpected non-directory in evidence segment directory");
        const auto path=entry.path();
        const auto name=path.filename().string();
        AttemptRange attempt{};
        if(fat_attempts){
            attempt=fat_attempt_range(name);
            if(fat_abandoned(path))continue;
            // Do not parse incomplete or torn metadata for a future
            // attempt. Its start is later than the durable prefix.
            if(attempt.start>=checkpoint_tick){uncommitted.push_back(path);continue;}
        }else{
            if(name.size()>=8&&name.substr(name.size()-8)==".pending"){uncommitted.push_back(path);continue;}
            if(name.size()>=9&&name.substr(name.size()-9)==".orphaned")continue;
            if(name.find(".orphaned.")!=std::string::npos)continue;
            if(name.size()<8||name.substr(name.size()-8)!=".segment")
                throw std::runtime_error("unknown evidence segment state");
        }
        const auto m=read_meta(path/"segment.meta");
        if(field(m,"schema")!=2||field(m,"requested_seed")!=seed||
           field(m,"accepted_seed")!=accepted||field(m,"cadence")!=cadence||
           m.at("source_revision")!=source_revision()||
           field(m,"profile_identity")!=storage::lab_full_archive_checkpoint::profile_identity()||
           field(m,"rules_id")!=laws.id||field(m,"mechanic_bits")!=laws.mechanic_bits)
            throw std::runtime_error("evidence segment belongs to another experiment");
        const auto status_value=m.find("status");
        if(status_value==m.end()||(status_value->second!="year"&&
           status_value->second!="complete"&&status_value->second!="capacity_stop"&&
           status_value->second!="archive_boundary"))
            throw std::runtime_error("invalid evidence segment status");
        if(m.at("metrics_scope")!="segment")
            throw std::runtime_error("evidence segment metrics scope mismatch");
        Segment s{field(m,"start_tick"),field(m,"end_tick"),field(m,"peak"),path};
        if(s.end<=s.start||s.peak<2)throw std::runtime_error("invalid evidence segment range or peak");
        if(fat_attempts&&(s.start!=attempt.start||s.end>attempt.planned_end||s.end>checkpoint_tick))
            throw std::runtime_error("committed FAT evidence range conflicts with its attempt");
        // A published segment beyond the checkpoint is an uncommitted attempt.
        // Preserve it, but do not require its output manifest to be complete.
        if(s.end>checkpoint_tick){uncommitted.push_back(path);continue;}
        verify_segment_file_manifest(path,m);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // A rewritten manifest cannot make a missing authoritative producer
        // look like an empty event history. Each file must include its header.
        const auto prefix="seed-"+std::to_string(seed);
        for(const auto* suffix:{".world-events.csv",".falls.csv",".impact-stock.csv",".impact-shelters.csv",".forage.csv",".disaster.csv",".career-positions.csv",".career-support.csv",
                ".farm-work.csv",".livestock-work.csv",".enclosure-stocks.csv",".food-work.csv",".food-stocks.csv",".food-withdrawals.csv",".portable-food-deliveries.csv",".animal-tracking.csv",".cooperative-hunting.csv",".seasonal-observations.csv",".migration-routes.csv",".carrying-work.csv",".carrying-stocks.csv",
                ".technology-tool-work.csv",".buildings.csv",".building-samples.csv",".building-counts.csv",
                ".pixels.csv",".disease.csv",".disease-rolls.csv",".pollution.csv",".services.csv",".food-council.csv",".polity-membership.csv",
                ".animal-harvests.csv",".materials.csv",".material-work.csv",
                ".material-handoffs.csv",".material-locations.csv",
                ".material-tools.csv",".material-tool-stocks.csv",".manure-work.csv",".manure-drops.csv",".cordage-work.csv",".cordage.csv",".clothing-work.csv",".equipment-production.csv",".military-service-events.csv",".wars.csv",".war-participants.csv",".prospecting.csv",".prospecting-state.csv"}){
            const auto required=path/(prefix+suffix);
            if(!fs::is_regular_file(fs::symlink_status(required))||!fs::file_size(required))
                throw std::runtime_error("missing required MVP evidence: "+required.string());
        }
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        const auto recovery_file=path/("seed-"+std::to_string(seed)+".recovery.csv");
        if(!fs::is_regular_file(fs::symlink_status(recovery_file))||!fs::file_size(recovery_file))
            throw std::runtime_error("missing required recovery evidence");
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
        const auto treatment_file=path/("seed-"+std::to_string(seed)+".water-treatment.csv");
        if(!fs::is_regular_file(fs::symlink_status(treatment_file))||!fs::file_size(treatment_file))
            throw std::runtime_error("missing required paid water treatment evidence");
#endif
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
        const auto conflict_file=path/("seed-"+std::to_string(seed)+".conflicts.csv");
        if(!fs::is_regular_file(fs::symlink_status(conflict_file))||!fs::file_size(conflict_file))
            throw std::runtime_error("missing required conflict evidence");
        const auto pulse_file=path/("seed-"+std::to_string(seed)+".conflict-pulses.csv");
        if(!fs::is_regular_file(fs::symlink_status(pulse_file))||!fs::file_size(pulse_file))
            throw std::runtime_error("missing required conflict pulse evidence");
#endif
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
        // A self-consistent manifest is insufficient if required experience
        // evidence was omitted entirely. Empty histories still have a header.
        const auto experience_file=path/("seed-"+std::to_string(seed)+".personality-events.csv");
        if(!fs::is_regular_file(fs::symlink_status(experience_file))||!fs::file_size(experience_file))
            throw std::runtime_error("missing required personality experience evidence");
#endif
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        const auto genesis_file=path/("seed-"+std::to_string(seed)+".genesis-events.csv");
        if(!fs::is_regular_file(fs::symlink_status(genesis_file))||!fs::file_size(genesis_file))
            throw std::runtime_error("missing required Genesis evidence");
#endif
        ledger.committed.push_back(s);ledger.peak=std::max(ledger.peak,s.peak);
    }
    std::sort(ledger.committed.begin(),ledger.committed.end(),
        [](const Segment& a,const Segment& b){return a.start<b.start;});
    std::uint64_t expected=0;
    for(const auto& s:ledger.committed){
        if(s.start!=expected)throw std::runtime_error("evidence segments do not form a continuous committed prefix");
        expected=s.end;
    }
    if(expected!=checkpoint_tick)
        throw std::runtime_error("checkpoint tick has no matching committed evidence prefix");
    verify(ledger);
    // Validate the complete committed prefix before any filesystem mutation.
    std::sort(uncommitted.begin(),uncommitted.end());
    if(quarantine)for(const auto& path:uncommitted){if(fat_attempts)fat_abandon(path);else orphan(path);}
    return ledger;
}
inline Ledger reconcile_segments(const fs::path& directory,std::uint64_t checkpoint_tick,
        std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    return reconcile_segments_checked(directory,checkpoint_tick,seed,accepted,cadence,[](const Ledger&){});
}
inline std::pair<fs::path,fs::path> new_segment_paths(const fs::path& directory,
        std::uint64_t start,std::uint64_t end){
    for(std::uint64_t attempt=0;;++attempt){
        const auto stem="segment-"+std::to_string(start)+"-"+std::to_string(end)+"-"+std::to_string(attempt);
        const auto pending=directory/(stem+".pending"),committed=directory/(stem+".segment");
        if(!fs::exists(pending)&&!fs::exists(committed))return {pending,committed};
    }
}
inline std::string segment_meta(std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence,
        std::uint64_t start,std::uint64_t end,std::uint64_t peak,const std::string& status,
        const fs::path& directory){
    const auto laws=world_step::persistable_laws(cadence);
    std::ostringstream out;
    out<<"schema=2\nrequested_seed="<<seed<<"\naccepted_seed="<<accepted
       <<"\ncadence="<<cadence<<"\nsource_revision="<<source_revision()
       <<"\nprofile_identity="<<storage::lab_full_archive_checkpoint::profile_identity()
       <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
       <<"\nstart_tick="<<start<<"\nend_tick="<<end<<"\npeak="<<peak
       <<"\nstatus="<<status<<"\nmetrics_scope=segment\n";
    append_segment_file_manifest(out,directory);
    return out.str();
}
}
