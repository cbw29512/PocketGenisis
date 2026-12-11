#pragma once
#include "lab_full_run_io.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace genesis::lab::full_engine::run_storage {
// Keep in sync with observatory_segment_prefix.MAX_SEGMENT_FILES.
inline constexpr unsigned max_segment_files=96;
inline bool safe_manifest_name(const std::string& name) noexcept {
    if(name.empty()||name=="."||name=="..")return false;
    for(const unsigned char c:name)
        if(!std::isalnum(c)&&c!='-'&&c!='_'&&c!='.')return false;
    return true;
}

// Stream the same IEEE CRC-32 polynomial used by storage::crc32. The fixed
// buffer keeps evidence verification independent of segment file size.
inline std::uint32_t evidence_file_crc32(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("cannot open evidence file for checksum");
    std::array<unsigned char,64*1024> buffer{};
    std::uint32_t crc=0xffffffffu;
    while(in){
        in.read(reinterpret_cast<char*>(buffer.data()),
                static_cast<std::streamsize>(buffer.size()));
        const auto count=in.gcount();
        for(std::streamsize i=0;i<count;++i){
            crc^=buffer[static_cast<std::size_t>(i)];
            for(unsigned bit=0;bit<8;++bit)
                crc=(crc>>1)^((0u-(crc&1u))&0xedb88320u);
        }
    }
    if(in.bad())throw std::runtime_error("evidence checksum read failed");
    return ~crc;
}
struct SegmentFile {
    std::string name;
    std::uint64_t bytes{};
    std::uint32_t crc{};
};
inline std::vector<SegmentFile> segment_files(const fs::path& directory) {
    std::vector<SegmentFile> files;
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!fs::is_regular_file(entry.symlink_status()))
            throw std::runtime_error("unexpected non-file in evidence segment");
        const auto name=entry.path().filename().string();
        if(name=="segment.meta")continue;
        if(!safe_manifest_name(name))
            throw std::runtime_error("unsafe evidence filename");
        files.push_back({name,static_cast<std::uint64_t>(fs::file_size(entry.path())),
                         evidence_file_crc32(entry.path())});
    }
    std::sort(files.begin(),files.end(),
        [](const SegmentFile& a,const SegmentFile& b){return a.name<b.name;});
    if(files.empty()||files.size()>max_segment_files)
        throw std::runtime_error("invalid evidence segment file count");
    return files;
}
inline void append_segment_file_manifest(std::ostringstream& out,const fs::path& directory) {
    const auto files=segment_files(directory);
    out<<"file_count="<<files.size()<<"\n";
    for(std::size_t i=0;i<files.size();++i){
        out<<"file_"<<i<<"_name="<<files[i].name<<"\n"
           <<"file_"<<i<<"_bytes="<<files[i].bytes<<"\n"
           <<"file_"<<i<<"_crc32="<<files[i].crc<<"\n";
    }
}
inline void verify_segment_file_manifest(const fs::path& directory,const Meta& meta) {
    const auto count=field(meta,"file_count");
    if(!count||count>max_segment_files)throw std::runtime_error("invalid evidence manifest count");
    std::vector<std::string> expected;
    expected.reserve(static_cast<std::size_t>(count));
    for(std::uint64_t i=0;i<count;++i){
        const auto key="file_"+std::to_string(i)+"_name";
        const auto found=meta.find(key);
        if(found==meta.end()||!safe_manifest_name(found->second))
            throw std::runtime_error("invalid evidence manifest filename");
        if(std::find(expected.begin(),expected.end(),found->second)!=expected.end())
            throw std::runtime_error("duplicate evidence manifest filename");
        const auto path=directory/found->second;
        if(!fs::is_regular_file(fs::symlink_status(path)))
            throw std::runtime_error("committed evidence file is missing or not regular");
        const auto bytes=field(meta,("file_"+std::to_string(i)+"_bytes").c_str());
        const auto crc=field(meta,("file_"+std::to_string(i)+"_crc32").c_str());
        if(crc>std::numeric_limits<std::uint32_t>::max()||
           fs::file_size(path)!=bytes||
           evidence_file_crc32(path)!=static_cast<std::uint32_t>(crc))
            throw std::runtime_error("committed evidence file checksum mismatch");
        expected.push_back(found->second);
    }
    for(const auto& entry:fs::directory_iterator(directory)){
        if(!fs::is_regular_file(entry.symlink_status()))
            throw std::runtime_error("unexpected non-file in committed evidence segment");
        const auto name=entry.path().filename().string();
        if(name=="segment.meta")continue;
        const auto found=std::find(expected.begin(),expected.end(),name);
        if(found==expected.end())throw std::runtime_error("unlisted file in committed evidence segment");
        expected.erase(found);
    }
    if(!expected.empty())throw std::runtime_error("committed evidence manifest is incomplete");
}
inline void verify_immutable_text(const fs::path& path,const std::string& content) {
    if(!fs::is_regular_file(fs::symlink_status(path)))
        throw std::runtime_error("required immutable evidence metadata is missing or not regular");
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("cannot read immutable evidence metadata");
    std::ostringstream saved;saved<<in.rdbuf();
    if(in.bad()||saved.str()!=content)
        throw std::runtime_error("immutable evidence metadata conflicts");
}
}
