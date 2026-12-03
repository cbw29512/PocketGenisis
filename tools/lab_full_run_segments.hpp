#pragma once
#include "lab_full_run_io.hpp"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace genesis::lab::full_engine::run_storage {
struct Segment {std::uint64_t start{},end{},peak{};};
struct Ledger {std::uint64_t peak{2};std::vector<Segment> committed;};
inline Ledger reconcile_segments(const fs::path& directory,std::uint64_t checkpoint_tick,
        std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    Ledger ledger;
    for(const auto& entry:fs::directory_iterator(directory)){
        const auto status=entry.symlink_status();
        if(!fs::is_directory(status))throw std::runtime_error("unexpected non-directory in evidence segment directory");
        const auto path=entry.path();
        const auto name=path.filename().string();
        if(name.size()>=8&&name.substr(name.size()-8)==".pending"){orphan(path);continue;}
        if(name.size()>=9&&name.substr(name.size()-9)==".orphaned")continue;
        if(name.find(".orphaned.")!=std::string::npos)continue;
        if(name.size()<8||name.substr(name.size()-8)!=".segment")
            throw std::runtime_error("unknown evidence segment state");
        const auto m=read_meta(path/"segment.meta");
        if(field(m,"schema")!=1||field(m,"requested_seed")!=seed||
           field(m,"accepted_seed")!=accepted||field(m,"cadence")!=cadence||
           m.at("source_revision")!=source_revision()||
           field(m,"profile_identity")!=storage::lab_full_checkpoint::profile_identity())
            throw std::runtime_error("evidence segment belongs to another experiment");
        const auto status_value=m.find("status");
        if(status_value==m.end()||(status_value->second!="year"&&
           status_value->second!="complete"&&status_value->second!="capacity_stop"))
            throw std::runtime_error("invalid evidence segment status");
        Segment s{field(m,"start_tick"),field(m,"end_tick"),field(m,"peak")};
        if(s.end<=s.start)throw std::runtime_error("invalid evidence segment tick range");
        if(s.end>checkpoint_tick){orphan(path);continue;}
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
        std::uint64_t start,std::uint64_t end,std::uint64_t peak,const std::string& status){
    std::ostringstream out;
    out<<"schema=1\nrequested_seed="<<seed<<"\naccepted_seed="<<accepted
       <<"\ncadence="<<cadence<<"\nsource_revision="<<source_revision()
       <<"\nprofile_identity="<<storage::lab_full_checkpoint::profile_identity()
       <<"\nstart_tick="<<start<<"\nend_tick="<<end<<"\npeak="<<peak
       <<"\nstatus="<<status<<"\nmetrics_scope=segment\n";
    return out.str();
}
}
