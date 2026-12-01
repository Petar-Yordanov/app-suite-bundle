#ifndef _WIN32
#ifndef __APPLE__
#include "types.hpp"
#include "health.hpp"
#include "nvme_log.hpp"
#include "topology.hpp"
#include "process_activity.hpp"
#include "group_io_linux.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <unistd.h>
#include <linux/nvme_ioctl.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <cerrno>
#include <array>
namespace ssd {
namespace fs=std::filesystem;
namespace {
std::string trimmed(std::string s){auto a=s.find_first_not_of(" \r\n\t");if(a==std::string::npos)return {};auto b=s.find_last_not_of(" \r\n\t");return s.substr(a,b-a+1);}
std::string readText(const fs::path& p){std::ifstream f(p);std::string s;std::getline(f,s);return trimmed(s);}
std::optional<U64> readUint(const fs::path& p){auto s=readText(p);try{if(s.empty())return {};std::size_t n=0;auto v=std::stoull(s,&n);if(n!=s.size())return {};return v;}catch(...){return {};}}
std::vector<linux_topology::MountEntry> mounts(){
    std::ifstream f("/proc/self/mountinfo");
    if(!f)return {};
    return linux_topology::parseMountInfo(std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()));
}
bool starts(const std::string& a,const char* b){return a.rfind(b,0)==0;}
bool ignoreNode(const std::string& s){return starts(s,"ram")||starts(s,"fd")||starts(s,"sr");}
bool isVirtual(const std::string& name){return starts(name,"loop")||starts(name,"zram")||starts(name,"dm-")||starts(name,"md")||starts(name,"nbd")||starts(name,"vd");}
std::string basename(std::string p){auto pos=p.find_last_of('/');return pos==std::string::npos?p:p.substr(pos+1);}
std::string procName(U64 pid){return readText("/proc/"+std::to_string(pid)+"/comm");}
}
class LinuxBackend final:public PlatformBackend {
public:
    GroupIoResult groupIo() override{return liveLinuxGroupIo();}
    bool populateNativeHealth(PhysicalDrive& d) override {
        if(!d.physical)return false;
        const std::string name=basename(d.path);
        if(!starts(name,"nvme"))return false;
        auto n=name.find('n',4);
        if(n==std::string::npos||n==4||n+1==name.size())return false;
        if(!std::all_of(name.begin()+4,name.begin()+n,[](unsigned char c){return std::isdigit(c);}))return false;
        if(!std::isdigit(static_cast<unsigned char>(name[n+1])))return false;
        const std::string controller="/dev/"+name.substr(0,n);
        const int fd=::open(controller.c_str(),O_RDONLY|O_CLOEXEC|O_NONBLOCK);
        if(fd<0){
            const int err=errno;
            d.smartCapability={err==EACCES||err==EPERM?CapabilityStatus::PermissionDenied:CapabilityStatus::TemporarilyUnavailable,
                "Linux NVME_IOCTL_ADMIN_CMD",err==EACCES||err==EPERM?"Controller requires permission":"NVMe controller device inaccessible"};
            d.smartError=d.smartCapability.detail;
            return true;
        }
        std::array<std::uint8_t,512> bytes{};
        nvme_admin_cmd cmd{};
        cmd.opcode=0x02;  // NVMe Admin Get Log Page, read-only
        cmd.nsid=0xffffffffu; // Controller-wide SMART / Health Information
        cmd.addr=static_cast<__u64>(reinterpret_cast<std::uintptr_t>(bytes.data()));
        cmd.data_len=static_cast<__u32>(bytes.size());
        cmd.cdw10=((static_cast<__u32>(bytes.size()/4-1))<<16)|0x02u;
        const int status=::ioctl(fd,NVME_IOCTL_ADMIN_CMD,&cmd);
        const int err=errno;
        ::close(fd);
        if(status!=0){
            d.smartCapability={err==EACCES||err==EPERM?CapabilityStatus::PermissionDenied:CapabilityStatus::TemporarilyUnavailable,
                "Linux NVME_IOCTL_ADMIN_CMD", status>0?"Controller rejected Get Log Page":"NVMe health log unavailable"};
            d.smartError=d.smartCapability.detail;
            return true;
        }
        return parseNvmeSmartLog(d,bytes.data(),bytes.size(),Clock::now(),"Linux NVMe admin Get Log Page");
    }

    std::vector<PhysicalDrive> enumerate() override {
        std::vector<PhysicalDrive> list;std::error_code ec;
        for(fs::directory_iterator it("/sys/block",fs::directory_options::skip_permission_denied,ec),end;!ec&&it!=end;it.increment(ec)){
            const auto& path=it->path();auto name=path.filename().string();if(ignoreNode(name))continue;
            PhysicalDrive d;d.path="/dev/"+name;d.id.stable=d.path;
            d.physical=!isVirtual(name);d.model=readText(path/"device/model");if(d.model.empty())d.model=name;
            d.serial=readText(path/"device/serial");d.firmware=readText(path/"device/firmware_rev");
            if(auto blocks=readUint(path/"size")){if(auto cap=safeMultiply(*blocks,512))d.capacityBytes=*cap;}
            auto removable=readUint(path/"removable");d.removable=removable&&*removable;
            std::error_code deviceEc;
            const auto deviceLink=fs::weakly_canonical(path/"device",deviceEc);
            d.bus=linux_topology::classifyTransport(name,deviceEc ? std::string{} : deviceLink.string());
            if(d.bus=="Virtual")d.physical=false;
            if(auto rotation=readUint(path/"queue/rotational");rotation&&*rotation==1)continue; // non-SSD rotational media
            if(!d.physical)d.smartCapability={CapabilityStatus::Unsupported,"sysfs","Virtual/mapped block device"};
            list.push_back(std::move(d));
        }
        std::sort(list.begin(),list.end(),[](const auto& a,const auto& b){return a.path<b.path;});
        return list;
    }
    void populateCounters(PhysicalDrive& d) override {
        auto name=basename(d.path);std::ifstream f(fs::path("/sys/block")/name/"stat");
        U64 rdCompleted=0,rdMerged=0,rdSectors=0,rdMs=0,wrCompleted=0,wrMerged=0,wrSectors=0;
        if(!(f>>rdCompleted>>rdMerged>>rdSectors>>rdMs>>wrCompleted>>wrMerged>>wrSectors))return;
        if(auto v=safeMultiply(rdSectors,512))d.diskReadBytes={v,"Linux /sys/block/stat",Clock::now(),"512-byte sectors"};
        if(auto v=safeMultiply(wrSectors,512))d.diskWriteBytes={v,"Linux /sys/block/stat",Clock::now(),"512-byte sectors"};
    }
    void populateVolumes(PhysicalDrive& d) override {
        const auto name=basename(d.path);
        const auto associated=linux_topology::dependentNodes("/sys/class/block",name);
        const auto mountList=mounts();
        for(const auto& node:associated){
            if(node==name)continue;
            std::string path="/dev/"+node;
            if(node.rfind("dm-",0)==0){
                auto mapped=readText(fs::path("/sys/class/block")/node/"dm/name");
                if(!mapped.empty())path="/dev/mapper/"+mapped;
            }
            auto majorMinor=readText(fs::path("/sys/class/block")/node/"dev");
            bool mounted=false;
            for(const auto& mount:mountList){
                if(mount.majorMinor!=majorMinor||majorMinor.empty())continue;
                d.volumes.push_back({path,mount.mount,mount.filesystem});mounted=true;
            }
            if(!mounted)d.volumes.push_back({path,"(unmounted)",""});
        }
        // Whole-device filesystems may have a mount directly on the physical node.
        const auto mm=readText(fs::path("/sys/class/block")/name/"dev");
        for(const auto& mount:mountList)if(!mm.empty()&&mount.majorMinor==mm)
            d.volumes.push_back({d.path,mount.mount,mount.filesystem});
    }
    std::vector<ProcessIoSnapshot> processes(unsigned& unreadable) override {
        std::vector<ProcessIoSnapshot> all;unreadable=0;std::error_code ec;
        for(fs::directory_iterator it("/proc",fs::directory_options::skip_permission_denied,ec),end;!ec&&it!=end;it.increment(ec)){
            auto name=it->path().filename().string();if(name.empty()||!std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isdigit(c);}))continue;
            U64 pid=0;try{pid=std::stoull(name);}catch(...){continue;}
            std::ifstream stat(it->path()/"stat");std::string line;std::getline(stat,line);
            auto close=line.rfind(')');if(close==std::string::npos)continue;
            std::istringstream statFields(line.substr(close+2));std::vector<std::string> fields;std::string token;
            while(statFields>>token)fields.push_back(token);
            if(fields.size()<20)continue;
            ProcessIoSnapshot p;p.id.pid=pid;p.name=procName(pid);if(p.name.empty())p.name=name;
            try{p.parentPid=std::stoull(fields[1]);p.id.startToken=std::stoull(fields[19]);}catch(...){continue;}
            std::ifstream cmd(it->path()/"cmdline",std::ios::binary);if(cmd){std::getline(cmd,p.executable,'\0');if(p.executable.size()>1024)p.executable.resize(1024);}
            std::ifstream f(it->path()/"io");
            if(!f){++unreadable;continue;}
            bool hasRead=false,hasWrite=false;std::string key;U64 n;
            while(f>>key>>n){if(key=="read_bytes:"){p.readBytes=n;hasRead=true;}else if(key=="write_bytes:"){p.writeBytes=n;hasWrite=true;}}
            if(!hasRead||!hasWrite){++unreadable;continue;}
            std::ifstream cgroup(it->path()/"cgroup");
            if(cgroup){
                std::string data(65537,'\0');cgroup.read(data.data(),data.size());data.resize(static_cast<std::size_t>(cgroup.gcount()));
                auto service=systemdService(data);
                if(!service.empty()){p.serviceNames.push_back(std::move(service));p.serviceSource="Linux systemd cgroup membership (process I/O)";}
            }
            p.explanation="Linux /proc/PID/io write_bytes: storage I/O attributed by kernel, not NAND writes";
            all.push_back(std::move(p));
        }
        return all;
    }
    std::string platformDiagnostics() const override {
        return "Linux x86_64; sysfs/procfs source; effective UID="+std::to_string(geteuid())+"; denied processes counted separately; service association via systemd cgroups when available; device-mapper/LVM/md mapping via sysfs slaves (multi-disk volumes appear under every backing device)";
    }
};
std::unique_ptr<PlatformBackend> makePlatformBackend(){return std::make_unique<LinuxBackend>();}
}
#endif
#endif
