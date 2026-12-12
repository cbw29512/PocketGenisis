#pragma once
#include <fstream>

#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
#include "../storage/posix_io.hpp"
#include <array>
#include <cstdint>
#include <limits>
#include <ostream>
#include <streambuf>
#include <string>

namespace genesis::lab {
// The full writer owns many CSV streams. FAT VFS may only offer a handful
// of open handles. Buffer each stream independently, but close the handle
// after every bounded append. Explicit flush syncs the file before the
// segment may be committed. No source-specific CSV encoding is duplicated.
class FatEvidenceBuffer final : public std::streambuf {
    std::string path_;
    std::array<char,512> bytes_{};
    std::uint64_t length_{};
    bool dirty_{},failed_{};
    void append(bool durable){
        if(failed_||path_.empty())throw std::runtime_error("unavailable FAT evidence stream");
        const auto count=static_cast<std::size_t>(pptr()-pbase());
        if(!count&&(!durable||!dirty_))return;
        try{
            storage::Fd file(::open(path_.c_str(),O_WRONLY|O_APPEND));
            if(file.value<0)throw storage::io_error("open FAT evidence");
            struct stat st{};
            if(::fstat(file.value,&st)!=0)throw storage::io_error("stat FAT evidence");
            if(!S_ISREG(st.st_mode)||st.st_size<0||static_cast<std::uint64_t>(st.st_size)!=length_)
                throw std::runtime_error("FAT evidence extent changed");
            if(count>UINT64_MAX-length_)throw std::runtime_error("FAT evidence length exhausted");
            std::size_t done=0;
            while(done<count){
                const auto n=::write(file.value,bytes_.data()+done,count-done);
                if(n<0&&errno==EINTR)continue;
                if(n<=0)throw storage::io_error("append FAT evidence");
                done+=static_cast<std::size_t>(n);
            }
            if(durable&&::fsync(file.value)!=0)throw storage::io_error("sync FAT evidence");
            file.close_checked();
            length_+=count;dirty_=!durable;
            setp(bytes_.data(),bytes_.data()+bytes_.size());
        }catch(...){failed_=true;throw;}
    }
protected:
    int sync() override{append(true);return 0;}
    int_type overflow(int_type c) override{
        append(false);
        if(!traits_type::eq_int_type(c,traits_type::eof())){
            *pptr()=traits_type::to_char_type(c);pbump(1);
        }
        return traits_type::not_eof(c);
    }
public:
    FatEvidenceBuffer(){setp(bytes_.data(),bytes_.data()+bytes_.size());}
    void open(const std::string& path){
        if(!path_.empty()||failed_)throw std::runtime_error("FAT evidence stream already opened");
        storage::Fd file(::open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600));
        if(file.value<0)throw storage::io_error("create FAT evidence");
        file.close_checked();path_=path;dirty_=true;
    }
    // A destructor cannot report a media failure. All live writers must
    // flush explicitly before the owning segment is admitted. Never retry a
    // failed partial append (doing so could duplicate bytes).
    ~FatEvidenceBuffer() override{
        if(!path_.empty()&&!failed_){try{append(true);}catch(...){}}
    }
};
class EvidenceFile final : public std::ostream {
    FatEvidenceBuffer buffer_;
public:
    EvidenceFile():std::ostream(nullptr){rdbuf(&buffer_);}
    explicit EvidenceFile(const std::string& path):EvidenceFile(){open(path);}
    void open(const std::string& path){
        try{buffer_.open(path);}catch(...){setstate(std::ios::failbit);}
    }
};
}
#else
namespace genesis::lab {using EvidenceFile=std::ofstream;}
#endif
