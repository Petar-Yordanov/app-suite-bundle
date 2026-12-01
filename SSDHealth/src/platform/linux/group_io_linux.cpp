#ifdef __linux__
#include "group_io_linux.hpp"
#include "group_io.hpp"
#include "topology.hpp"
#include <sys/stat.h>
#include <sys/vfs.h>
#include <linux/magic.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <fstream>
#include <algorithm>
#include <map>

namespace ssd {
namespace fs=std::filesystem;
namespace {
constexpr auto source="Linux cgroup v2 io.stat";
std::string identity(const fs::path& path){struct stat st{};if(stat(path.c_str(),&st)!=0)return {};
    return std::to_string(st.st_dev)+":"+std::to_string(st.st_ino);}
std::optional<std::string> readBounded(const fs::path& path,int& error){
    error=0;const int fd=open(path.c_str(),O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0){error=errno;return {};}
    struct stat st{};if(fstat(fd,&st)!=0||!S_ISREG(st.st_mode)){close(fd);error=EINVAL;return {};}
    std::string out;char buffer[8192];
    for(;;){const auto n=read(fd,buffer,sizeof(buffer));if(n<0&&errno==EINTR)continue;
        if(n<0){error=errno;break;}if(n==0)break;
        if(out.size()+static_cast<std::size_t>(n)>1024*1024){error=EFBIG;break;}
        out.append(buffer,static_cast<std::size_t>(n));}
    close(fd);if(error)return {};return out;
}
bool isCgroup2(const fs::path& path){struct statfs st{};return statfs(path.c_str(),&st)==0&&st.f_type==CGROUP2_SUPER_MAGIC;}
}
GroupIoResult readLinuxGroupIo(const fs::path& root,const fs::path& devices){
    GroupIoResult result;result.capability.source=source;
    std::error_code ec;
    const bool exists=fs::is_directory(root,ec);
    if(!exists){result.capability={ec==std::errc::permission_denied?CapabilityStatus::PermissionDenied:CapabilityStatus::Unsupported,source,"cgroup root unavailable"};return result;}
    std::size_t visited=0,groups=0,readable=0,failed=0,denied=0;bool limited=false;
    std::map<std::string,std::pair<std::string,std::string>> deviceNames;
    auto readGroup=[&](const fs::path& directory){
        ++groups;const auto before=identity(directory);int error=0;auto content=readBounded(directory/"io.stat",error);
        if(!content){++failed;if(error==EACCES||error==EPERM)++denied;return;}
        auto rows=parseGroupIoStat(*content);
        if(!rows||before.empty()||identity(directory)!=before){++failed;return;}
        ++readable;
        const auto group="/"+directory.lexically_relative(root).generic_string();
        for(const auto& counter:*rows){
            if(result.rows.size()>=4096){limited=true;return;}
            auto [it,inserted]=deviceNames.try_emplace(counter.device);
            if(inserted){
                const auto path=devices/counter.device;std::error_code nameError;auto real=fs::canonical(path,nameError);
                if(!nameError)it->second={identity(path),real.filename().string()};
            }
            result.rows.push_back({group,before,counter.device,it->second.first,it->second.second,counter.readBytes,counter.writeBytes,{},{}});
        }
    };
    for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;!ec&&it!=end;it.increment(ec)){
        if(++visited>16384||groups>=1024||limited){limited=true;break;}
        if(it.depth()>=24)it.disable_recursion_pending();
        std::error_code typeError;const auto type=it->symlink_status(typeError);
        if(typeError||!fs::is_directory(type))continue;
        if(isServiceGroup(it->path().filename().string()))readGroup(it->path());
    }
    if(ec){++failed;if(ec==std::errc::permission_denied)++denied;}
    if(readable){result.capability.state=CapabilityStatus::Supported;}
    else if(denied){result.capability.state=CapabilityStatus::PermissionDenied;}
    else result.capability.state=CapabilityStatus::TemporarilyUnavailable;
    result.capability.detail="Readable service groups: "+std::to_string(readable)+"/"+std::to_string(groups)+"; unavailable: "+std::to_string(failed)+". Rows can overlap hierarchically; never sum them or infer NAND wear.";
    if(limited)result.capability.detail+=" Scan limit reached; partial coverage.";
    if(!groups)result.capability.detail+=" No visible systemd service cgroups.";
    return result;
}
GroupIoResult liveLinuxGroupIo(){
    fs::path root="/sys/fs/cgroup";
    if(!isCgroup2(root)){
        int error=0;auto data=readBounded("/proc/self/mountinfo",error);
        if(data)for(const auto& entry:linux_topology::parseMountInfo(*data)){
            if(entry.filesystem=="cgroup2"&&isCgroup2(entry.mount)){root=entry.mount;break;}
        }
    }
    if(!isCgroup2(root))return {{CapabilityStatus::Unsupported,source,"No accessible cgroup v2 mount; service-device accounting unavailable"},{}};
    return readLinuxGroupIo(root,"/sys/dev/block");
}
}
#endif
