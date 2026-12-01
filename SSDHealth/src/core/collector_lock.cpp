#include "collector_lock.hpp"
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace ssd {
struct CollectorLock::State {
#ifdef _WIN32
    HANDLE file{INVALID_HANDLE_VALUE};
    ~State(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
#else
    int fd{-1};
    ~State(){if(fd>=0)close(fd);}
#endif
};
CollectorLock::CollectorLock(const std::filesystem::path& directory):state_(std::make_unique<State>()){
    if(directory.empty())throw std::runtime_error("History directory is empty");
    std::error_code ec;std::filesystem::create_directories(directory,ec);
    if(ec)throw std::runtime_error("Cannot create collector directory: "+ec.message());
    const auto file=directory/"collector.lock";
#ifdef _WIN32
    state_->file=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(state_->file==INVALID_HANDLE_VALUE){
        const auto error=GetLastError();
        if(error==ERROR_SHARING_VIOLATION||error==ERROR_LOCK_VIOLATION)throw std::runtime_error("Another SSDHealth collector is using this history directory");
        throw std::runtime_error("Cannot open collector lock (Windows error "+std::to_string(error)+")");
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(state_->file,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))
        throw std::runtime_error("Collector lock must be a regular local file");
#else
    state_->fd=open(file.c_str(),O_CREAT|O_RDWR|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK,0600);
    if(state_->fd<0)throw std::runtime_error("Cannot open collector lock (errno "+std::to_string(errno)+")");
    struct stat status{};
    if(fstat(state_->fd,&status)!=0||!S_ISREG(status.st_mode)||status.st_uid!=geteuid()||status.st_nlink!=1)
        throw std::runtime_error("Collector lock must be a regular user-owned file");
    if(flock(state_->fd,LOCK_EX|LOCK_NB)!=0){
        if(errno==EWOULDBLOCK||errno==EAGAIN)throw std::runtime_error("Another SSDHealth collector is using this history directory");
        throw std::runtime_error("Cannot acquire collector lock (errno "+std::to_string(errno)+")");
    }
#endif
}
CollectorLock::~CollectorLock()=default;
}
