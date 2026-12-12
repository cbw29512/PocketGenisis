#pragma once
#include "lab_full_archive_checkpoint.hpp"
#include "lab_full_history_index.hpp"
#include <charconv>
#include <filesystem>
#include <optional>

namespace genesis::storage::lab_full_archive_checkpoint {
static std::optional<std::uint64_t> segment_first(const std::string& name) {
    constexpr const char* prefix="lab-history-";
    constexpr const char* suffix=".pglh";
    if(name.rfind(prefix,0)!=0)return std::nullopt;
    const auto prefix_size=std::char_traits<char>::length(prefix);
    const auto suffix_size=std::char_traits<char>::length(suffix);
    if(name.size()<=prefix_size+suffix_size||
       name.compare(name.size()-suffix_size,suffix_size,suffix)!=0)
        throw std::runtime_error("malformed full-lab history filename");
    const auto first=name.data()+prefix_size;
    const auto last=name.data()+name.size()-suffix_size;
    std::uint64_t value{};const auto parsed=std::from_chars(first,last,value);
    if(parsed.ec!=std::errc{}||parsed.ptr!=last)
        throw std::runtime_error("invalid full-lab history segment ordinal");
    return value;
}
inline std::optional<lab_full_history::Segment> pending_segment(
        const std::string& directory,const Snapshot& snapshot,
        const lab_full_history::DiskIndex& history) {
    const auto prefix=history.count();bool found=false;
    for(const auto& entry:std::filesystem::directory_iterator(directory)) {
        const auto first=segment_first(entry.path().filename().string());
        if(!first||*first<prefix)continue;
        if(*first>prefix||found)
            throw std::runtime_error("unexpected future full-lab history segment");
        found=true;
    }
    if(!found)return std::nullopt;
    auto pending=lab_full_history::load_segment(directory,snapshot.context.seed,
                                                 prefix,profile_identity());
    const auto& world=snapshot.state->world;
    if(pending.records.empty()||pending.records.size()>lab_full_history::segment_capacity||
       pending.records.size()>world.archive_count)
        throw std::runtime_error("pending full-lab retirement exceeds resident archive");
    lab_full_history::Segment expected{profile_identity(),world.seed,prefix,{}};
    expected.records.assign(world.archive.begin(),
        world.archive.begin()+static_cast<std::ptrdiff_t>(pending.records.size()));
    if(lab_full_history::encode(expected)!=lab_full_history::encode(pending))
        throw std::runtime_error("pending full-lab retirement differs from checkpoint tail");
    return pending;
}
}
