#pragma once
#include "lab_full_history_segment.hpp"
#include "host_checkpoint_io.hpp"

namespace genesis::storage::lab_full_history {
inline std::string history_path(const std::string& directory,std::uint64_t first) {
    return directory+"/lab-history-"+std::to_string(first)+".pglh";
}
inline void publish_segment(const std::string& directory,const Segment& segment) {
    const auto bytes=encode(segment);
    const auto target=history_path(directory,segment.first);
    Fd dir(::open(directory.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC));
    if(dir.value<0)throw io_error("open full-lab history directory");
    const auto existing=read_file(target,segment_limit);
    if(!existing.missing) {
        if(existing.bytes!=bytes)throw std::runtime_error("immutable full-lab history conflict");
        if(::fsync(dir.value)!=0)throw io_error("sync full-lab history directory");
        return;
    }
    std::string temporary=directory+"/.lab-history-XXXXXX";
    Fd fd(::mkstemp(temporary.data()));
    if(fd.value<0)throw io_error("create full-lab history temporary file");
    try {
        std::size_t offset=0;
        while(offset<bytes.size()) {
            const auto n=::write(fd.value,bytes.data()+offset,bytes.size()-offset);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw io_error("write full-lab history segment");
            offset+=static_cast<std::size_t>(n);
        }
        if(::fsync(fd.value)!=0)throw io_error("sync full-lab history segment");
        fd.close_checked();
        if(read_file(temporary,segment_limit).bytes!=bytes)
            throw std::runtime_error("full-lab history readback differs");
        if(::link(temporary.c_str(),target.c_str())!=0)
            throw io_error("publish immutable full-lab history segment");
        if(::unlink(temporary.c_str())!=0)throw io_error("remove full-lab history temporary file");
        if(::fsync(dir.value)!=0)throw io_error("sync full-lab history directory");
    }catch(...) {
        ::unlink(temporary.c_str());
        throw;
    }
}
inline Segment load_segment(const std::string& directory,std::uint64_t seed,
                            std::uint64_t first,std::uint64_t profile_identity) {
    const auto stored=read_file(history_path(directory,first),segment_limit);
    if(stored.missing)throw std::runtime_error("missing committed full-lab history segment");
    auto segment=decode(stored.bytes,profile_identity);
    if(segment.seed!=seed||segment.first!=first)
        throw std::runtime_error("full-lab history segment identity mismatch");
    return segment;
}
}
