#pragma once
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace genesis::storage {
// Shared POSIX I/O helpers are independent of checkpoint wire format.
inline std::runtime_error io_error(const char* operation) {
    return std::runtime_error(std::string(operation)+": "+std::strerror(errno));
}
struct Fd {
    int value{-1};
    explicit Fd(int fd):value(fd) {}
    Fd(const Fd&)=delete;
    Fd& operator=(const Fd&)=delete;
    ~Fd(){if(value>=0) ::close(value);}
    void close_checked() {
        const int fd=value;value=-1;
        if(::close(fd)!=0) throw io_error("close");
    }
};
}
