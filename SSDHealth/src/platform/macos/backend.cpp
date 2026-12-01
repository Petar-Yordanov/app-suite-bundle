#ifdef __APPLE__
#include "types.hpp"
#include <IOKit/IOKitLib.h>
#include <IOKit/storage/IOMedia.h>
#include <IOKit/storage/IOBlockStorageDriver.h>
#include <CoreFoundation/CoreFoundation.h>
#include <libproc.h>
#include <sys/resource.h>
#include <unistd.h>
#include <vector>
#include <string>
#include <memory>
#include <optional>
namespace ssd {
namespace {
std::string cfString(CFTypeRef ref){
    if(!ref||CFGetTypeID(ref)!=CFStringGetTypeID())return {};
    char buf[2048]{};return CFStringGetCString(static_cast<CFStringRef>(ref),buf,sizeof(buf),kCFStringEncodingUTF8)?std::string(buf):std::string{};
}
std::string property(io_registry_entry_t e,CFStringRef key){
    CFTypeRef v=IORegistryEntryCreateCFProperty(e,key,kCFAllocatorDefault,0);
    auto text=cfString(v);if(v)CFRelease(v);return text;
}
U64 propertyNumber(io_registry_entry_t e,CFStringRef key){
    U64 n=0;CFTypeRef v=IORegistryEntryCreateCFProperty(e,key,kCFAllocatorDefault,0);
    if(v&&CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue(static_cast<CFNumberRef>(v),kCFNumberSInt64Type,&n);
    if(v)CFRelease(v);return n;
}
std::optional<U64> diskStat(io_registry_entry_t service,CFStringRef field){
    CFTypeRef table=IORegistryEntryCreateCFProperty(service,CFSTR(kIOBlockStorageDriverStatisticsKey),kCFAllocatorDefault,0);
    if(!table)return {};
    std::optional<U64> result;
    if(CFGetTypeID(table)==CFDictionaryGetTypeID()){
        auto entry=CFDictionaryGetValue(static_cast<CFDictionaryRef>(table),field);
        if(entry&&CFGetTypeID(entry)==CFNumberGetTypeID()){
            std::int64_t value=-1;
            if(CFNumberGetValue(static_cast<CFNumberRef>(entry),kCFNumberSInt64Type,&value)&&value>=0)result=static_cast<U64>(value);
        }
    }
    CFRelease(table);return result;
}
}
class MacBackend final:public PlatformBackend {
public:
    std::vector<PhysicalDrive> enumerate() override {
        std::vector<PhysicalDrive> out;io_iterator_t it=0;
        auto* dict=IOServiceMatching(kIOMediaClass);
        if(IOServiceGetMatchingServices(kIOMainPortDefault,dict,&it)!=KERN_SUCCESS)return out;
        io_object_t media;
        while((media=IOIteratorNext(it))){
            CFTypeRef whole=IORegistryEntryCreateCFProperty(media,CFSTR(kIOMediaWholeKey),kCFAllocatorDefault,0);
            bool isWhole=whole&&CFGetTypeID(whole)==CFBooleanGetTypeID()&&CFBooleanGetValue(static_cast<CFBooleanRef>(whole));
            if(whole)CFRelease(whole);
            if(!isWhole){IOObjectRelease(media);continue;}
            auto bsd=property(media,CFSTR(kIOMediaBSDNameKey));
            if(bsd.empty()){IOObjectRelease(media);continue;}
            PhysicalDrive d;d.path="/dev/"+bsd;d.id.stable=d.path;
            d.capacityBytes=propertyNumber(media,CFSTR(kIOMediaSizeKey));
            d.model=bsd;d.bus="IOKit media";
            CFTypeRef eject=IORegistryEntryCreateCFProperty(media,CFSTR(kIOMediaEjectableKey),kCFAllocatorDefault,0);
            if(eject&&CFGetTypeID(eject)==CFBooleanGetTypeID())d.removable=CFBooleanGetValue(static_cast<CFBooleanRef>(eject));
            if(eject)CFRelease(eject);
            io_registry_entry_t parent=0;
            if(IORegistryEntryGetParentEntry(media,kIOServicePlane,&parent)==KERN_SUCCESS){
                for(int depth=0;depth<5;++depth){
                    auto m=property(parent,CFSTR("Model"));if(!m.empty())d.model=m;
                    auto serial=property(parent,CFSTR("Serial Number"));if(!serial.empty())d.serial=serial;
                    io_registry_entry_t next=0;
                    if(IORegistryEntryGetParentEntry(parent,kIOServicePlane,&next)!=KERN_SUCCESS){IOObjectRelease(parent);break;}
                    IOObjectRelease(parent);parent=next;
                    if(depth==4)IOObjectRelease(parent);
                }
            }
            out.push_back(std::move(d));IOObjectRelease(media);
        }
        IOObjectRelease(it);return out;
    }
    void populateCounters(PhysicalDrive& d) override {
        // Best-effort IOBlockStorageDriver statistics: bytes since driver start,
        // not lifetime NAND writes. Apple's NVMe stack may not expose these.
        if(!d.physical || d.path.rfind("/dev/",0)!=0)return;
        const auto bsd=d.path.substr(5);
        io_iterator_t iterator=0;
        auto* matching=IOServiceMatching(kIOMediaClass);
        if(IOServiceGetMatchingServices(kIOMainPortDefault,matching,&iterator)!=KERN_SUCCESS)return;
        io_object_t media=0;
        while((media=IOIteratorNext(iterator))){
            if(property(media,CFSTR(kIOMediaBSDNameKey))!=bsd){IOObjectRelease(media);continue;}
            io_registry_entry_t parent=media;
            IOObjectRetain(parent);
            for(int depth=0;depth<12;++depth){
                auto written=diskStat(parent,CFSTR(kIOBlockStorageDriverStatisticsBytesWrittenKey));
                auto read=diskStat(parent,CFSTR(kIOBlockStorageDriverStatisticsBytesReadKey));
                if(written||read){
                    auto at=Clock::now();
                    if(written)d.diskWriteBytes={*written,"macOS IOBlockStorageDriver statistics",at,"OS driver bytes since initialization"};
                    if(read)d.diskReadBytes={*read,"macOS IOBlockStorageDriver statistics",at,"OS driver bytes since initialization"};
                    break;
                }
                io_registry_entry_t next=0;
                if(IORegistryEntryGetParentEntry(parent,kIOServicePlane,&next)!=KERN_SUCCESS)break;
                IOObjectRelease(parent);parent=next;
            }
            IOObjectRelease(parent);IOObjectRelease(media);break;
        }
        IOObjectRelease(iterator);
    }
    void populateVolumes(PhysicalDrive&) override { /* APFS container-to-media graph requires DiskArbitration traversal */ }
    std::vector<ProcessIoSnapshot> processes(unsigned& unreadable) override {
        unreadable=0;std::vector<ProcessIoSnapshot> out;
        int bytes=proc_listpids(PROC_ALL_PIDS,0,nullptr,0);if(bytes<=0)return out;
        std::vector<pid_t> pids(bytes/sizeof(pid_t)+32,0);
        bytes=proc_listpids(PROC_ALL_PIDS,0,pids.data(),int(pids.size()*sizeof(pid_t)));
        if(bytes<=0)return out;
        for(int i=0;i<bytes/int(sizeof(pid_t));++i){pid_t pid=pids[i];if(pid<=0)continue;
            struct proc_bsdinfo info{};
            if(proc_pidinfo(pid,PROC_PIDTBSDINFO,0,&info,sizeof(info))!=sizeof(info)){++unreadable;continue;}
            struct rusage_info_v4 usage{};
            if(proc_pid_rusage(pid,RUSAGE_INFO_V4,reinterpret_cast<rusage_info_t*>(&usage))!=0){++unreadable;continue;}
            ProcessIoSnapshot p;p.id.pid=U64(pid);p.id.startToken=U64(info.pbi_start_tvsec)*1000000+info.pbi_start_tvusec;
            p.parentPid=info.pbi_ppid;p.name=info.pbi_name;p.readBytes=usage.ri_diskio_bytesread;
            p.writeBytes=usage.ri_diskio_byteswritten;p.explanation="macOS proc_pid_rusage disk I/O accounting; permissions vary, not NAND wear";
            char path[PROC_PIDPATHINFO_MAXSIZE]{};if(proc_pidpath(pid,path,sizeof(path))>0)p.executable=path;
            out.push_back(std::move(p));
        }
        return out;
    }
    std::string platformDiagnostics() const override {
        return "macOS ARM64; IOKit media and libproc; EUID="+std::to_string(geteuid())+"; internal SMART and device attribution may be unavailable";
    }
};
std::unique_ptr<PlatformBackend> makePlatformBackend(){return std::make_unique<MacBackend>();}
}
#endif
