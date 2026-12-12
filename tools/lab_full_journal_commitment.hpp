#pragma once
#include "lab_full_run_segments.hpp"
#include "../storage/lab_full_fat_slots.hpp"
#include <array>

namespace genesis::lab::full_engine::run_storage {
// Canonical ordered byte stream: interval, count, then length-delimited
// names and full content (including the manifest). This is independent of
// directory iteration order and cannot be rewritten merely by updating CRCs.
using JournalPrefix=storage::lab_full_device::JournalPrefix;
class JournalFingerprint {
    JournalPrefix current_{};
    void byte(unsigned char value) noexcept{
        current_.fingerprint^=value;current_.fingerprint*=1099511628211ULL;
    }
    void scalar(std::uint64_t value) noexcept{
        for(unsigned i=0;i<8;++i){byte(static_cast<unsigned char>(value&255u));value>>=8;}
    }
    void text(const std::string& value){
        scalar(value.size());for(unsigned char c:value)byte(c);
    }
    void file(const fs::path& directory,const std::string& name){
        const auto path=directory/name;
        if(!fs::is_regular_file(fs::symlink_status(path)))
            throw std::runtime_error("journal commitment source is missing");
        const auto size=fs::file_size(path);
        text(name);scalar(size);
        std::ifstream in(path,std::ios::binary);
        if(!in)throw std::runtime_error("journal commitment source unavailable");
        std::array<unsigned char,4096> chunk{};
        std::uint64_t seen=0;
        while(in){
            in.read(reinterpret_cast<char*>(chunk.data()),chunk.size());
            const auto n=static_cast<std::size_t>(in.gcount());
            if(seen>size||n>size-seen)throw std::runtime_error("journal source length changed");
            seen+=n;for(std::size_t i=0;i<n;++i)byte(chunk[i]);
        }
        if(in.bad()||!in.eof()||seen!=size)
            throw std::runtime_error("journal commitment source read failed");
    }
public:
    JournalPrefix prefix()const noexcept{return current_;}
    void append(const Segment& segment){
        const auto meta=read_meta(segment.path/"segment.meta");
        const auto count=field(meta,"file_count");
        if(!count||count>max_segment_files||current_.count==UINT64_MAX)
            throw std::runtime_error("invalid journal commitment extent");
        std::vector<std::string> names{"segment.meta"};
        for(std::uint64_t i=0;i<count;++i){
            const auto name=meta.at("file_"+std::to_string(i)+"_name");
            if(!safe_manifest_name(name))throw std::runtime_error("invalid journal source name");
            names.push_back(name);
        }
        std::sort(names.begin(),names.end());
        if(std::adjacent_find(names.begin(),names.end())!=names.end())
            throw std::runtime_error("duplicate journal source name");
        text("PGFD-journal-v2");scalar(segment.start);scalar(segment.end);scalar(names.size());
        for(const auto& name:names)file(segment.path,name);
        ++current_.count;
    }
};
struct VerifiedJournal {Ledger ledger;JournalPrefix prefix;};
// Both the runtime and the offline reader use exactly the same source
// commitment and identity validation. Observation never quarantines attempts.
inline VerifiedJournal verify_fat_journal(const fs::path& directory,
        std::uint64_t tick,std::uint64_t seed,std::uint64_t accepted,std::uint64_t cadence,
        const storage::world_identity::Identity& identity,std::uint64_t prior_tick,
        const JournalPrefix& prior,bool quarantine){
    const auto bytes=storage::identity_manifest::encode(identity);
    const std::string identity_bytes(bytes.begin(),bytes.end());
    JournalFingerprint chain;
    auto ledger=reconcile_segments_checked(directory,tick,seed,accepted,cadence,
        [&](const Ledger& validated){
            bool matched=prior_tick==0&&prior==JournalPrefix{};
            for(const auto& segment:validated.committed){
                verify_immutable_text(segment.path/"journal-identity.pgim",identity_bytes);
                chain.append(segment);
                if(segment.end==prior_tick)matched=chain.prefix()==prior;
            }
            if(!matched)throw std::runtime_error("checkpoint-bound journal prefix mismatch");
        },true,quarantine);
    return {std::move(ledger),chain.prefix()};
}

}
