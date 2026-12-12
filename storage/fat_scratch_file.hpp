#pragma once
#include "byte_codec.hpp"
#include "posix_io.hpp"
#include <array>
#include <algorithm>
#include <limits>

namespace genesis::storage::lab_full_device {
// FAT's VFS is not a POSIX sparse-file or hard-link filesystem. Scratch
// files are derived, allocated explicitly, and never replace committed
// immutable segments. A crashed process may leave named scratch files.
class ScratchFile {
    std::string path_;
    int fd_{-1};
    std::uint64_t size_{};
    void seek(std::uint64_t offset) const {
        if(offset>static_cast<std::uint64_t>(std::numeric_limits<off_t>::max())||
           ::lseek(fd_,static_cast<off_t>(offset),SEEK_SET)!=static_cast<off_t>(offset))
            throw io_error("seek full device scratch");
    }
    void write_all(const std::uint8_t* data,std::size_t size){
        std::size_t done=0;
        while(done<size){
            const auto n=::write(fd_,data+done,size-done);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw io_error("write full device scratch");
            done+=static_cast<std::size_t>(n);
        }
    }
public:
    ScratchFile(const std::string& directory,const char* kind){
        // Exclusive named scratch avoids unlinking open files on FAT or
        // overwriting another open index. Bounded stale-file exhaustion is
        // explicit recovery, not a reason to erase existing files.
        for(unsigned attempt=0;attempt<64;++attempt){
            path_=directory+"/.pgfd-"+kind+"-"+std::to_string(attempt);
            fd_=::open(path_.c_str(),O_RDWR|O_CREAT|O_EXCL,0600);
            if(fd_>=0)return;
            if(errno!=EEXIST)throw io_error("create full device scratch");
        }
        throw std::runtime_error("full device scratch cleanup required");
    }
    ScratchFile(const ScratchFile&)=delete;
    ScratchFile& operator=(const ScratchFile&)=delete;
    ~ScratchFile(){if(fd_>=0){::close(fd_);::unlink(path_.c_str());}}
    std::uint64_t size() const noexcept{return size_;}
    void extend(std::uint64_t target){
        if(target<size_||target>static_cast<std::uint64_t>(std::numeric_limits<off_t>::max()))
            throw std::runtime_error("full device scratch bound invalid");
        seek(size_);
        const std::array<std::uint8_t,4096> zeros{};
        while(size_<target){
            const auto n=static_cast<std::size_t>(std::min<std::uint64_t>(zeros.size(),target-size_));
            write_all(zeros.data(),n);size_+=n;
        }
    }
    Bytes read(std::uint64_t offset,std::size_t size) const {
        if(offset>size_||size>size_-offset)throw std::runtime_error("full device scratch read exceeds extent");
        seek(offset);Bytes bytes(size);std::size_t done=0;
        while(done<size){
            const auto n=::read(fd_,bytes.data()+done,size-done);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw io_error("read full device scratch");
            done+=static_cast<std::size_t>(n);
        }
        return bytes;
    }
    void write(std::uint64_t offset,const Bytes& bytes){
        if(offset>size_||bytes.size()>size_-offset)throw std::runtime_error("full device scratch write exceeds extent");
        seek(offset);write_all(bytes.data(),bytes.size());
    }
};
}
