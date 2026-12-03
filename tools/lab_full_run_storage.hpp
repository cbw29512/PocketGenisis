#pragma once
#include "lab_full_profile.hpp"
#include "../storage/lab_full_host_checkpoint.hpp"
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>
#include <sys/stat.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
namespace genesis::lab::full_engine::run_storage {
namespace fs=std::filesystem;
using Meta=std::map<std::string,std::string>;
inline std::uint64_t number(const std::string& value,const char* name){
    if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error(std::string("invalid ")+name);
    return std::stoull(value);
}
inline Meta read_meta(const fs::path& path){
    std::ifstream in(path);if(!in)throw std::runtime_error("missing run metadata: "+path.string());
    Meta result;std::string line;
    while(std::getline(in,line)){
        const auto at=line.find('=');if(at==std::string::npos||!at)throw std::runtime_error("malformed run metadata");
        if(!result.emplace(line.substr(0,at),line.substr(at+1)).second)
            throw std::runtime_error("duplicate run metadata key");
    }
    if(!in.eof())throw std::runtime_error("run metadata read failed");
    return result;
}
inline std::uint64_t field(const Meta& m,const char* key){
    const auto at=m.find(key);if(at==m.end())throw std::runtime_error(std::string("missing metadata ")+key);
    return number(at->second,key);
}
inline void sync_directory(const fs::path& path){
    const int fd=::open(path.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(fd<0)throw storage::io_error("open evidence directory");
    if(::fsync(fd)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("sync evidence directory");}
    if(::close(fd)!=0)throw storage::io_error("close evidence directory");
}
inline void write_atomic(const fs::path& target,const std::string& content){
    const auto parent=target.parent_path();
    std::string pattern=(parent/("."+target.filename().string()+".tmp-XXXXXX")).string();
    std::vector<char> name(pattern.begin(),pattern.end());name.push_back('\0');
    int fd=::mkstemp(name.data());if(fd<0)throw storage::io_error("create evidence metadata");
    try{
        std::size_t offset=0;
        while(offset<content.size()){
            const auto n=::write(fd,content.data()+offset,content.size()-offset);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw storage::io_error("write evidence metadata");
            offset+=static_cast<std::size_t>(n);
        }
        if(::fsync(fd)!=0)throw storage::io_error("sync evidence metadata");
        if(::close(fd)!=0)throw storage::io_error("close evidence metadata");
        fd=-1;
        if(::rename(name.data(),target.c_str())!=0)throw storage::io_error("publish evidence metadata");
        sync_directory(parent);
    }catch(...){if(fd>=0)::close(fd);::unlink(name.data());throw;}
}
inline void immutable_text(const fs::path& path,const std::string& content){
    if(fs::exists(path)){
        std::ifstream in(path,std::ios::binary);std::ostringstream saved;saved<<in.rdbuf();
        if(!in||saved.str()!=content)throw std::runtime_error("immutable evidence metadata conflicts");
        return;
    }
    write_atomic(path,content);
}
inline void sync_segment_contents(const fs::path& directory){
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!entry.is_regular_file())throw std::runtime_error("unexpected non-file in pending evidence segment");
        const int fd=::open(entry.path().c_str(),O_RDONLY|O_CLOEXEC|O_NOFOLLOW);
        if(fd<0)throw storage::io_error("open evidence output for sync");
        struct stat info{};
        if(::fstat(fd,&info)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("stat evidence output");}
        if(!S_ISREG(info.st_mode)){::close(fd);throw std::runtime_error("evidence output is not a regular file");}
        if(::fsync(fd)!=0){const int saved=errno;::close(fd);errno=saved;throw storage::io_error("sync evidence output");}
        if(::close(fd)!=0)throw storage::io_error("close evidence output");
    }
    sync_directory(directory);
}
inline void rename_synced(const fs::path& from,const fs::path& to){
    if(fs::exists(to))throw std::runtime_error("evidence segment destination already exists");
    if(::rename(from.c_str(),to.c_str())!=0)throw storage::io_error("publish evidence segment");
    sync_directory(to.parent_path());
}
inline void orphan(const fs::path& path){
    auto target=fs::path(path.string()+".orphaned");
    for(unsigned n=1;fs::exists(target);++n)target=fs::path(path.string()+".orphaned."+std::to_string(n));
    rename_synced(path,target);
}
inline std::string run_meta(std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    const auto laws=world_step::persistable_laws(cadence);
    std::ostringstream out;
    out<<"schema=1\nrequested_seed="<<seed<<"\naccepted_seed="<<accepted
       <<"\ncadence="<<cadence<<"\nprofile_identity="<<storage::lab_full_checkpoint::profile_identity()
       <<"\nrules_id="<<laws.id<<"\nmechanic_bits="<<laws.mechanic_bits
       <<"\nticks_per_year="<<ticks_per_year<<"\nmap_width="<<width<<"\nmap_height="<<height
       <<"\nactive_capacity="<<descendant_capacity<<"\nhistory_capacity="<<history_capacity<<"\n";
    return out.str();
}
inline void verify_run_meta(const fs::path& path,std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence){
    const auto m=read_meta(path);
    if(field(m,"schema")!=1||field(m,"requested_seed")!=seed||field(m,"accepted_seed")!=accepted||
       field(m,"cadence")!=cadence||field(m,"profile_identity")!=storage::lab_full_checkpoint::profile_identity()||
       field(m,"ticks_per_year")!=ticks_per_year||field(m,"map_width")!=width||field(m,"map_height")!=height||
       field(m,"active_capacity")!=descendant_capacity||field(m,"history_capacity")!=history_capacity)
        throw std::runtime_error("run metadata does not match seed, cadence or compiled profile");
    const auto laws=world_step::persistable_laws(cadence);
    if(field(m,"rules_id")!=laws.id||field(m,"mechanic_bits")!=laws.mechanic_bits)
        throw std::runtime_error("run rules identity mismatch");
}
struct Segment {std::uint64_t start{},end{},peak{};};
struct Ledger {std::uint64_t peak{2};std::vector<Segment> committed;};
inline Ledger reconcile_segments(const fs::path& directory,std::uint64_t checkpoint_tick,
                                 std::uint64_t seed,std::uint64_t cadence){
    Ledger ledger;
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!entry.is_directory())throw std::runtime_error("unexpected file in evidence segment directory");
        const auto path=entry.path(),name=path.filename().string();
        if(name.size()>=8&&name.substr(name.size()-8)==".pending"){orphan(path);continue;}
        if(name.size()>=9&&name.substr(name.size()-9)==".orphaned")continue;
        if(name.find(".orphaned.")!=std::string::npos)continue;
        if(name.size()<8||name.substr(name.size()-8)!=".segment")
            throw std::runtime_error("unknown evidence segment state");
        const auto m=read_meta(path/"segment.meta");
        if(field(m,"schema")!=1||field(m,"requested_seed")!=seed||field(m,"cadence")!=cadence||
           field(m,"profile_identity")!=storage::lab_full_checkpoint::profile_identity())
            throw std::runtime_error("evidence segment belongs to another experiment");
        Segment s{field(m,"start_tick"),field(m,"end_tick"),field(m,"peak")};
        if(s.end<=s.start)throw std::runtime_error("invalid evidence segment tick range");
        if(s.end>checkpoint_tick){orphan(path);continue;}
        ledger.committed.push_back(s);ledger.peak=std::max(ledger.peak,s.peak);
    }
    std::sort(ledger.committed.begin(),ledger.committed.end(),[](const Segment& a,const Segment& b){return a.start<b.start;});
    std::uint64_t expected=0;
    for(const auto& s:ledger.committed){
        if(s.start!=expected)throw std::runtime_error("evidence segments do not form a continuous committed prefix");
        expected=s.end;
    }
    if(expected!=checkpoint_tick)throw std::runtime_error("checkpoint tick has no matching committed evidence prefix");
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
inline std::string segment_meta(std::uint64_t seed,std::uint64_t cadence,
        std::uint64_t start,std::uint64_t end,std::uint64_t peak,const std::string& status){
    std::ostringstream out;
    out<<"schema=1\nrequested_seed="<<seed<<"\ncadence="<<cadence
       <<"\nprofile_identity="<<storage::lab_full_checkpoint::profile_identity()
       <<"\nstart_tick="<<start<<"\nend_tick="<<end<<"\npeak="<<peak
       <<"\nstatus="<<status<<"\n";
    return out.str();
}
}
