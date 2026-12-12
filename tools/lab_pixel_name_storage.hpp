#pragma once
#include "../storage/byte_codec.hpp"
#include "../storage/posix_io.hpp"
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
#include "../storage/fat_scratch_file.hpp"
#endif
#include <array>
#include <cstdlib>
#include <limits>
#include <memory>
#include <string>

namespace genesis::lab::identity {
struct Name {std::string given;std::uint64_t namesake{};};
struct NameRow {Name name;bool honored{};};
// Derived, disposable index. All names are rebuilt from authoritative
// genealogy in ID order. Keep the scratch file on the run's storage.
class DiskNames {
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
    storage::lab_full_device::ScratchFile file_;
#else
    std::unique_ptr<storage::Fd> fd_;
#endif
    static constexpr std::size_t letters=8,row_bytes=8+8+letters+1+4;
    static off_t offset(std::uint64_t id) {
        const auto max=static_cast<std::uint64_t>(std::numeric_limits<off_t>::max());
        if(!id||(id-1)>(max-row_bytes)/row_bytes)
            throw std::runtime_error("name index offset exhausted");
        return static_cast<off_t>((id-1)*row_bytes);
    }
public:
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
    explicit DiskNames(const std::string& directory):file_(directory,"names"){}
#else
    explicit DiskNames(const std::string& directory):fd_(std::make_unique<storage::Fd>(-1)){
        auto path=directory+"/.lab-names-XXXXXX";
        fd_->value=::mkstemp(path.data());
        if(fd_->value<0)throw storage::io_error("create name index");
        if(::unlink(path.c_str())!=0)throw storage::io_error("unlink name index");
    }
#endif
    void put(std::uint64_t id,const NameRow& row){
        if(row.name.given.empty()||row.name.given.size()>letters||
           row.name.namesake>=id)
            throw std::runtime_error("invalid name index row");
        storage::Writer out;out.bytes.reserve(row_bytes);
        out.field(id);out.field(row.name.namesake);
        for(std::size_t i=0;i<letters;++i)
            out.field(static_cast<std::uint8_t>(i<row.name.given.size()?row.name.given[i]:0));
        out.field(static_cast<std::uint8_t>(row.honored));
        out.field(storage::crc32(out.bytes,out.bytes.size()));
        const auto start=offset(id);
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
        const auto end=static_cast<std::uint64_t>(start)+row_bytes;
        if(end>file_.size())file_.extend(end);
        file_.write(static_cast<std::uint64_t>(start),out.bytes);
#else
        for(std::size_t done=0;done<out.bytes.size();){
            const auto n=::pwrite(fd_->value,out.bytes.data()+done,out.bytes.size()-done,
                                  start+static_cast<off_t>(done));
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw storage::io_error("write name index");
            done+=static_cast<std::size_t>(n);
        }
#endif
    }
    NameRow read(std::uint64_t id) const {
        const auto start=offset(id);
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
        auto bytes=file_.read(static_cast<std::uint64_t>(start),row_bytes);
#else
        storage::Bytes bytes(row_bytes);
        for(std::size_t done=0;done<bytes.size();){
            const auto n=::pread(fd_->value,bytes.data()+done,bytes.size()-done,
                                 start+static_cast<off_t>(done));
            if(n<0&&errno==EINTR)continue;
            if(n<0)throw storage::io_error("read name index");
            if(!n)throw std::runtime_error("truncated name index");
            done+=static_cast<std::size_t>(n);
        }
#endif
        const auto end=bytes.size()-4;
        storage::Reader tail{bytes,end,bytes.size()};std::uint32_t crc{};tail.field(crc);
        if(crc!=storage::crc32(bytes,end))throw std::runtime_error("name index CRC mismatch");
        storage::Reader in{bytes,0,end};std::uint64_t stored{};NameRow row{};
        in.field(stored);in.field(row.name.namesake);
        bool padded=false;
        for(std::size_t i=0;i<letters;++i){
            std::uint8_t c{};in.field(c);
            if(!c){padded=true;continue;}
            if(padded||!((c>='A'&&c<='Z')||(c>='a'&&c<='z')))
                throw std::runtime_error("invalid name index characters");
            row.name.given+=static_cast<char>(c);
        }
        std::uint8_t honored{};in.field(honored);
        if(in.pos!=end||stored!=id||row.name.given.empty()||
           row.name.namesake>=id||honored>1)
            throw std::runtime_error("invalid name index identity");
        row.honored=honored!=0;return row;
    }
};
}
