#pragma once
#include "lab_full_run_manifest.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_military_history.hpp"
#include "lab_military_individual_history.hpp"
#endif
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace genesis::lab::full_engine::run_storage {
struct Segment {std::uint64_t start{},end{},peak{};fs::path path{};};
struct Ledger {std::uint64_t peak{2};std::vector<Segment> committed;};
inline Ledger reconcile_segments(const fs::path& directory,std::uint64_t checkpoint_tick,
        std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,const military_history::Prefix* checkpoint_history=nullptr
        ,military_history::ProductionProof* production_proof=nullptr
        ,const military::production::Prefix* retired_production=nullptr
        ,military_history::ProposalProof* proposal_proof=nullptr
        ,const military::strategic::Book* checkpoint_proposals=nullptr
        ,military_history::EventProof* event_proof=nullptr
        ,const integrated::State* checkpoint_state=nullptr
        ,const storage::lab_full_history::DiskIndex* checkpoint_deaths=nullptr
#endif
        ){
    Ledger ledger;
    std::vector<fs::path> uncommitted;
    const auto laws=world_step::persistable_laws(cadence);
    for(const auto& entry:fs::directory_iterator(directory)){
        const auto status=entry.symlink_status();
        if(!fs::is_directory(status))throw std::runtime_error("unexpected non-directory in evidence segment directory");
        const auto path=entry.path();
        const auto name=path.filename().string();
        if(name.size()>=8&&name.substr(name.size()-8)==".pending"){uncommitted.push_back(path);continue;}
        if(name.size()>=9&&name.substr(name.size()-9)==".orphaned")continue;
        if(name.find(".orphaned.")!=std::string::npos)continue;
        if(name.size()<8||name.substr(name.size()-8)!=".segment")
            throw std::runtime_error("unknown evidence segment state");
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
        // A published segment beyond the checkpoint is an uncommitted attempt.
        // Preserve it, but do not require its output manifest to be complete.
        if(s.end>checkpoint_tick){uncommitted.push_back(path);continue;}
        verify_segment_file_manifest(path,m);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // A rewritten manifest cannot make a missing authoritative producer
        // look like an empty event history. Each file must include its header.
        const auto prefix="seed-"+std::to_string(seed);
        for(const auto* suffix:{".world-events.csv",".falls.csv",".impact-stock.csv",".impact-shelters.csv",".forage.csv",".disaster.csv",".career-positions.csv",".career-support.csv",
                ".farm-work.csv",".livestock-work.csv",".enclosure-stocks.csv",".food-work.csv",".food-stocks.csv",".food-withdrawals.csv",
                ".technology-tool-work.csv",".buildings.csv",".building-samples.csv",".building-counts.csv",
                ".pixels.csv",".disease.csv",".disease-rolls.csv",".pollution.csv",".services.csv",".food-council.csv",".polity-membership.csv",
                ".animal-harvests.csv",".materials.csv",".material-work.csv",
                ".material-handoffs.csv",".material-locations.csv",
                ".material-tools.csv",".material-tool-stocks.csv",".manure-work.csv",".manure-drops.csv",".cordage-work.csv",".cordage.csv",".clothing-work.csv",".protective-work.csv",".military-history.csv",".military-individual.csv"}){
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The manifest protects the bytes in each file. The cursor chain
    // additionally proves they represent the loaded checkpoint's actual
    // resident ledgers, not an independently rewritten empty history.
    military_history::Prefix archived{};
    military_individual::Proof individual{};
    for(const auto& s:ledger.committed){
        std::ifstream in(s.path/("seed-"+std::to_string(seed)+".military-history.csv"));
        if(!in)throw std::runtime_error("cannot open committed military history");
        archived=military_history::read_segment(in,s.start,s.end,archived,production_proof,proposal_proof,event_proof);
        if(!checkpoint_state||!checkpoint_deaths)
            throw std::runtime_error("missing individual military checkpoint context");
        std::ifstream history(s.path/("seed-"+std::to_string(seed)+".military-individual.csv"));
        if(!history)throw std::runtime_error("cannot open committed individual military history");
        military_individual::read_segment(history,s.start,s.end,accepted,checkpoint_state->world.next_citizen_id,
            individual,[&](std::uint64_t id){return military_individual::find_death(*checkpoint_state,*checkpoint_deaths,id);});
    }
    if(checkpoint_history&&!military_history::equal(archived,*checkpoint_history))
        throw std::runtime_error("committed military history differs from checkpoint");
    if(retired_production&&(!production_proof||
        !military::production::matches(production_proof->prefix,*retired_production)))
        throw std::runtime_error("retired production summary differs from durable evidence");
    if(checkpoint_proposals&&(!proposal_proof||!proposal_proof->matches(*checkpoint_proposals)))
        throw std::runtime_error("strategic cache differs from durable evidence");
    if(checkpoint_state&&(!event_proof||!event_proof->matches(*checkpoint_state)))
        throw std::runtime_error("retired military events differ from durable evidence");
    if(checkpoint_state&&(!checkpoint_deaths||!individual.matches(*checkpoint_state)||
       individual.deaths!=military_individual::lifetime_deaths(*checkpoint_state,*checkpoint_deaths)))
        throw std::runtime_error("individual military history differs from checkpoint and death archive");
    if(checkpoint_tick&&!checkpoint_history)
        throw std::runtime_error("missing checkpoint military history verification");
#endif
    // Validate the complete committed prefix before any filesystem mutation.
    std::sort(uncommitted.begin(),uncommitted.end());
    for(const auto& path:uncommitted)orphan(path);
    return ledger;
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
