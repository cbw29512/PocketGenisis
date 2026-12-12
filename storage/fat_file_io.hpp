#pragma once
#include "byte_codec.hpp"
#include <algorithm>
#include <string>
#include <utility>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
namespace genesis::storage {
struct FatFileRead {Bytes bytes;bool missing{};};
// ESP32 FAT VFS adapter. Caller must keep the verified card mounted and
// serialize access. Only the inactive checkpoint may be truncated.
// FAT directory updates are not assumed atomic; qualification must include
// physical interruptions. The other slot is never modified by publish().
class FatFiles {
    std::string dir_;
    static std::runtime_error error(const char* action){
        return std::runtime_error(std::string(action)+": "+std::strerror(errno));
    }
    struct File {
        int fd;
        explicit File(int n):fd(n){}
        File(const File&)=delete;
        File& operator=(const File&)=delete;
        ~File(){if(fd>=0)::close(fd);}
        void finish(){const int n=fd;fd=-1;if(::close(n)!=0)throw error("close");}
    };
    void require_directory() const {
        struct stat st{};
        if(::stat(dir_.c_str(),&st)!=0)throw error("stat world directory");
        if(!S_ISDIR(st.st_mode))throw std::runtime_error("world directory unavailable");
    }
public:
    explicit FatFiles(std::string directory):dir_(std::move(directory)){}
    bool empty_directory() const {
        require_directory();
        DIR* d=::opendir(dir_.c_str());
        if(!d)throw error("open world directory");
        bool empty=true;
        int failure=0;
        for(;;){
            errno=0;
            const auto* entry=::readdir(d);
            if(!entry){failure=errno;break;}
            if(std::strcmp(entry->d_name,".")&&std::strcmp(entry->d_name,"..")){empty=false;break;}
        }
        if(::closedir(d)!=0)throw error("close world directory");
        if(failure){errno=failure;throw error("read world directory");}
        return empty;
    }
    FatFileRead read_path(const std::string& name,std::size_t maximum) const {
        require_directory();
        File f(::open(name.c_str(),O_RDONLY));
        if(f.fd<0){
            if(errno==ENOENT){require_directory();return {{},true};}
            throw error("open read");
        }
        struct stat st{};
        if(::fstat(f.fd,&st)!=0)throw error("stat file");
        if(!S_ISREG(st.st_mode))throw std::runtime_error("not regular file");
        if(st.st_size<0||static_cast<std::uint64_t>(st.st_size)>maximum)return {{},false};
        Bytes bytes(static_cast<std::size_t>(st.st_size));
        std::size_t pos=0;
        while(pos<bytes.size()){
            const auto n=::read(f.fd,bytes.data()+pos,std::min<std::size_t>(4096,bytes.size()-pos));
            if(n<0&&errno==EINTR)continue;
            if(n<0)throw error("read");
            if(!n)return {{},false};
            pos+=static_cast<std::size_t>(n);
        }
        std::uint8_t extra{};ssize_t n;
        do{n=::read(f.fd,&extra,1);}while(n<0&&errno==EINTR);
        if(n<0)throw error("verify length");
        if(n)return {{},false};
        f.finish();return {std::move(bytes),false};
    }
    bool verify_path(const std::string& name,const Bytes& expected) const {
        require_directory();
        File f(::open(name.c_str(),O_RDONLY));
        if(f.fd<0)throw error("open readback");
        struct stat st{};
        if(::fstat(f.fd,&st)!=0)throw error("stat readback");
        if(!S_ISREG(st.st_mode)||st.st_size<0||
           static_cast<std::uint64_t>(st.st_size)!=expected.size())return false;
        std::uint8_t chunk[4096];
        std::size_t offset=0;
        while(offset<expected.size()){
            const auto n=::read(f.fd,chunk,std::min(sizeof(chunk),expected.size()-offset));
            if(n<0&&errno==EINTR)continue;
            if(n<0)throw error("readback");
            if(!n||std::memcmp(chunk,expected.data()+offset,static_cast<std::size_t>(n)))return false;
            offset+=static_cast<std::size_t>(n);
        }
        std::uint8_t extra{};ssize_t n;
        do{n=::read(f.fd,&extra,1);}while(n<0&&errno==EINTR);
        if(n<0)throw error("verify readback length");
        f.finish();return n==0;
    }
    void write_path(const std::string& name,const Bytes& bytes,int mode){
        require_directory();
        File f(::open(name.c_str(),O_WRONLY|O_CREAT|mode,0600));
        if(f.fd<0)throw error("open write");
        std::size_t pos=0;
        while(pos<bytes.size()){
            const auto n=::write(f.fd,bytes.data()+pos,std::min<std::size_t>(4096,bytes.size()-pos));
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw error("write");
            pos+=static_cast<std::size_t>(n);
        }
        if(::fsync(f.fd)!=0)throw error("sync");
        f.finish();
    }
};
}
