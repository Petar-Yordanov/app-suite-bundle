#ifdef _WIN32
#define NOMINMAX
#include "types.hpp"
#include "nvme_log.hpp"
#include <windows.h>
#include <winioctl.h>
#include <tlhelp32.h>
#include <algorithm>
#include <string>
#include <vector>
#include <memory>
#include <array>
#include <cstdint>
#include <cstddef>
#include <map>
namespace ssd {
namespace {
std::string utf8(const std::wstring& w){if(w.empty())return {};int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,nullptr,0,nullptr,nullptr);if(n<=0)return {};std::string r(n,'\0');WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,r.data(),n,nullptr,nullptr);r.pop_back();return r;}
std::string asciiField(const std::vector<char>& raw,DWORD offset){
    if(offset==0||offset>=raw.size())return {};
    auto p=raw.data()+offset;auto end=std::find(p,raw.data()+raw.size(),'\0');return std::string(p,end);
}
std::string busName(STORAGE_BUS_TYPE bus){switch(bus){
    case BusTypeNvme:return "NVMe";case BusTypeSata:return "SATA";case BusTypeUsb:return "USB bridge";
    case BusTypeSas:return "SAS";case BusTypeScsi:return "SCSI";case BusTypeRAID:return "RAID";
    case BusTypeVirtual:return "Virtual";case BusTypeFileBackedVirtual:return "File-backed virtual";
    default:return "Unknown";
}}
struct Handle {HANDLE h{INVALID_HANDLE_VALUE};explicit Handle(HANDLE v=INVALID_HANDLE_VALUE):h(v){}~Handle(){if(h!=INVALID_HANDLE_VALUE && h!=nullptr)CloseHandle(h);}operator bool()const{return h!=INVALID_HANDLE_VALUE&&h!=nullptr;}};
struct ServiceHandle {SC_HANDLE h;~ServiceHandle(){if(h)CloseServiceHandle(h);}};
std::map<DWORD,std::vector<std::string>> serviceProcessMap(){
    std::map<DWORD,std::vector<std::string>> result;
    ServiceHandle manager{OpenSCManagerW(nullptr,nullptr,SC_MANAGER_ENUMERATE_SERVICE)};
    if(!manager.h)return result;
    // SCM supports paged enumeration. Do not request elevation or service-control access.
    std::vector<BYTE> buffer(256*1024);
    DWORD resume=0;
    for(unsigned page=0;page<128;++page){
        DWORD needed=0,count=0;
        const bool ok=EnumServicesStatusExW(manager.h,SC_ENUM_PROCESS_INFO,SERVICE_WIN32,SERVICE_ACTIVE,
            buffer.data(),static_cast<DWORD>(buffer.size()),&needed,&count,&resume,nullptr)!=FALSE;
        const auto error=ok?ERROR_SUCCESS:GetLastError();
        if(!ok&&error!=ERROR_MORE_DATA)break;
        auto* entries=reinterpret_cast<const ENUM_SERVICE_STATUS_PROCESSW*>(buffer.data());
        for(DWORD i=0;i<count;++i){
            const auto& status=entries[i].ServiceStatusProcess;
            if(status.dwProcessId==0||!entries[i].lpServiceName)continue;
            if(status.dwCurrentState!=SERVICE_RUNNING&&status.dwCurrentState!=SERVICE_PAUSED&&
               status.dwCurrentState!=SERVICE_PAUSE_PENDING&&status.dwCurrentState!=SERVICE_CONTINUE_PENDING)continue;
            result[status.dwProcessId].push_back(utf8(entries[i].lpServiceName));
        }
        if(ok||count==0)break;
    }
    for(auto& [pid,names]:result){std::sort(names.begin(),names.end());names.erase(std::unique(names.begin(),names.end()),names.end());}
    return result;
}
}
class WindowsBackend final:public PlatformBackend {
public:
    bool populateNativeHealth(PhysicalDrive& d) override {
        if(!d.physical || d.bus!="NVMe")return false;
        auto name=L"\\\\.\\"+std::wstring(d.id.stable.begin(),d.id.stable.end());
        Handle h(CreateFileW(name.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,0,nullptr));
        if(!h){
            d.smartCapability={GetLastError()==ERROR_ACCESS_DENIED?CapabilityStatus::PermissionDenied:CapabilityStatus::TemporarilyUnavailable,
                "Windows protocol query","Cannot open physical disk for NVMe SMART query"};
            return true;
        }
        // Documented Windows 10+ StorageDeviceProtocolSpecificProperty / NVMe log page 0x02.
        // The query's AdditionalParameters is a variable-sized in/out region.
        alignas(STORAGE_PROTOCOL_DATA_DESCRIPTOR) std::array<unsigned char,4096> bytes{};
        auto* query=reinterpret_cast<STORAGE_PROPERTY_QUERY*>(bytes.data());
        query->PropertyId=StorageDeviceProtocolSpecificProperty;
        query->QueryType=PropertyStandardQuery;
        auto* protocol=reinterpret_cast<STORAGE_PROTOCOL_SPECIFIC_DATA*>(query->AdditionalParameters);
        protocol->ProtocolType=ProtocolTypeNvme;
        protocol->DataType=NVMeDataTypeLogPage;
        protocol->ProtocolDataRequestValue=0x02; // SMART / Health Information log
        protocol->ProtocolDataRequestSubValue=0;
        protocol->ProtocolDataOffset=sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA);
        protocol->ProtocolDataLength=512;
        DWORD length=0;
        if(!DeviceIoControl(h.h,IOCTL_STORAGE_QUERY_PROPERTY,bytes.data(),DWORD(bytes.size()),
                            bytes.data(),DWORD(bytes.size()),&length,nullptr)){
            const auto error=GetLastError();
            d.smartCapability={error==ERROR_ACCESS_DENIED?CapabilityStatus::PermissionDenied:CapabilityStatus::TemporarilyUnavailable,
                "Windows protocol query","NVMe Get Log Page not available through storage stack"};
            return true;
        }
        if(length<sizeof(STORAGE_PROTOCOL_DATA_DESCRIPTOR)){
            d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"Windows protocol query","Truncated NVMe protocol descriptor"};
            return true;
        }
        const auto* descriptor=reinterpret_cast<const STORAGE_PROTOCOL_DATA_DESCRIPTOR*>(bytes.data());
        const auto& returned=descriptor->ProtocolSpecificData;
        const std::size_t offset=offsetof(STORAGE_PROTOCOL_DATA_DESCRIPTOR,ProtocolSpecificData)+returned.ProtocolDataOffset;
        if(returned.ProtocolDataOffset<sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA) || returned.ProtocolDataLength<512 ||
           offset>length || length-offset<512 || offset>bytes.size() || bytes.size()-offset<512){
            d.smartCapability={CapabilityStatus::TemporarilyUnavailable,"Windows protocol query","NVMe health log missing or malformed"};
            return true;
        }
        return parseNvmeSmartLog(d,bytes.data()+offset,512,Clock::now(),"Windows NVMe protocol query");
    }
    std::vector<PhysicalDrive> enumerate() override {
        std::vector<PhysicalDrive> list;
        for(DWORD n=0;n<64;++n){
            auto name=L"\\\\.\\PhysicalDrive"+std::to_wstring(n);
            Handle h(CreateFileW(name.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr));
            if(!h)continue;
            PhysicalDrive d;d.id.stable="PhysicalDrive"+std::to_string(n);d.path="//./"+d.id.stable;
            STORAGE_PROPERTY_QUERY q{};q.PropertyId=StorageDeviceProperty;q.QueryType=PropertyStandardQuery;
            std::vector<char> buffer(4096,0);DWORD used=0;
            if(DeviceIoControl(h.h,IOCTL_STORAGE_QUERY_PROPERTY,&q,sizeof(q),buffer.data(),DWORD(buffer.size()),&used,nullptr) && used>=sizeof(STORAGE_DEVICE_DESCRIPTOR)){
                auto* p=reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*>(buffer.data());
                d.model=asciiField(buffer,p->ProductIdOffset);d.serial=asciiField(buffer,p->SerialNumberOffset);
                d.firmware=asciiField(buffer,p->ProductRevisionOffset);d.bus=busName(p->BusType);
                d.removable=p->RemovableMedia!=FALSE;
                d.physical=p->BusType!=BusTypeVirtual&&p->BusType!=BusTypeFileBackedVirtual;
            }
            GET_LENGTH_INFORMATION length{};
            if(DeviceIoControl(h.h,IOCTL_DISK_GET_LENGTH_INFO,nullptr,0,&length,sizeof(length),&used,nullptr))d.capacityBytes=static_cast<U64>(length.Length.QuadPart);
            if(d.model.empty())d.model=d.id.stable;
            if(d.bus.empty())d.bus="Unknown";
            // If Windows can explicitly tell us this incurs seek penalty, it is rotational media.
            STORAGE_PROPERTY_QUERY seek{};seek.PropertyId=StorageDeviceSeekPenaltyProperty;seek.QueryType=PropertyStandardQuery;
            DEVICE_SEEK_PENALTY_DESCRIPTOR penalty{};
            if(DeviceIoControl(h.h,IOCTL_STORAGE_QUERY_PROPERTY,&seek,sizeof(seek),&penalty,sizeof(penalty),&used,nullptr)
                && penalty.IncursSeekPenalty)continue;
            list.push_back(std::move(d));
        }
        return list;
    }
    void populateCounters(PhysicalDrive& d) override {
        std::wstring p=L"\\\\.\\"+std::wstring(d.id.stable.begin(),d.id.stable.end());
        Handle h(CreateFileW(p.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr));
        if(!h)return;DISK_PERFORMANCE stat{};DWORD used=0;
        if(DeviceIoControl(h.h,IOCTL_DISK_PERFORMANCE,nullptr,0,&stat,sizeof(stat),&used,nullptr)){
            if(stat.BytesRead.QuadPart>=0)d.diskReadBytes={static_cast<U64>(stat.BytesRead.QuadPart),"Windows IOCTL_DISK_PERFORMANCE",Clock::now(),"OS-level disk I/O"};
            if(stat.BytesWritten.QuadPart>=0)d.diskWriteBytes={static_cast<U64>(stat.BytesWritten.QuadPart),"Windows IOCTL_DISK_PERFORMANCE",Clock::now(),"OS-level disk I/O"};
        }
    }
    void populateVolumes(PhysicalDrive& d) override {
        std::wstring volume(MAX_PATH,0);HANDLE find=FindFirstVolumeW(volume.data(),DWORD(volume.size()));
        if(find==INVALID_HANDLE_VALUE)return;
        do {
            auto raw=std::wstring(volume.c_str());
            if(raw.size()<5)continue;
            auto query=raw.substr(0,raw.size()-1); // remove trailing backslash for CreateFile
            Handle h(CreateFileW(query.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr));
            if(!h)continue;
            alignas(VOLUME_DISK_EXTENTS) char buffer[4096]{};DWORD used=0;
            if(!DeviceIoControl(h.h,IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS,nullptr,0,buffer,sizeof(buffer),&used,nullptr))continue;
            auto* ext=reinterpret_cast<VOLUME_DISK_EXTENTS*>(buffer);
            bool match=false;
            for(DWORD i=0;i<ext->NumberOfDiskExtents;++i)if("PhysicalDrive"+std::to_string(ext->Extents[i].DiskNumber)==d.id.stable)match=true;
            if(!match)continue;
            wchar_t paths[2048]{};DWORD needed=0;
            if(GetVolumePathNamesForVolumeNameW(raw.c_str(),paths,2048,&needed)){
                for(const wchar_t* p=paths;*p;p+=wcslen(p)+1)d.volumes.push_back({utf8(raw),utf8(p),""});
            } else d.volumes.push_back({utf8(raw),"(no mount path)",""});
        } while(FindNextVolumeW(find,volume.data(),DWORD(volume.size())));
        FindVolumeClose(find);
    }
    std::vector<ProcessIoSnapshot> processes(unsigned& unreadable) override {
        unreadable=0;std::vector<ProcessIoSnapshot> out;
        const auto services=serviceProcessMap();
        Handle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));if(!snap)return out;
        PROCESSENTRY32W entry{};entry.dwSize=sizeof(entry);
        if(!Process32FirstW(snap.h,&entry))return out;
        do {
            Handle h(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID));
            if(!h){++unreadable;continue;}
            IO_COUNTERS counters{};FILETIME create{},exit{},kernel{},user{};
            if(!GetProcessIoCounters(h.h,&counters)||!GetProcessTimes(h.h,&create,&exit,&kernel,&user)){++unreadable;continue;}
            ProcessIoSnapshot p;p.id.pid=entry.th32ProcessID;p.parentPid=entry.th32ParentProcessID;
            p.id.startToken=(U64(create.dwHighDateTime)<<32)|create.dwLowDateTime;
            p.name=utf8(entry.szExeFile);p.readBytes=counters.ReadTransferCount;p.writeBytes=counters.WriteTransferCount;
            wchar_t exe[32768]{};DWORD size=32768;
            if(QueryFullProcessImageNameW(h.h,0,exe,&size))p.executable=utf8(exe);
            if(auto it=services.find(entry.th32ProcessID);it!=services.end()){
                p.serviceNames=it->second;p.serviceSource="Windows SCM PID association (shared host I/O, not individual service I/O)";
            }
            p.explanation="Windows GetProcessIoCounters WriteTransferCount: process I/O can include non-disk transfers; not NAND wear";
            out.push_back(std::move(p));
        } while(Process32NextW(snap.h,&entry));
        return out;
    }
    std::string platformDiagnostics() const override {
        BOOL admin=FALSE;SID_IDENTIFIER_AUTHORITY nt={SECURITY_NT_AUTHORITY};PSID group=nullptr;
        if(AllocateAndInitializeSid(&nt,2,SECURITY_BUILTIN_DOMAIN_RID,DOMAIN_ALIAS_RID_ADMINS,0,0,0,0,0,0,&group)){
            CheckTokenMembership(nullptr,group,&admin);FreeSid(group);
        }
        return std::string("Windows x64; GetProcessIoCounters + STORAGE IOCTL; SCM best-effort service PID association; admin membership=")+(admin?"yes":"no")+"; actual elevation/physical disk counter permission may differ";
    }
};
std::unique_ptr<PlatformBackend> makePlatformBackend(){return std::make_unique<WindowsBackend>();}
}
#endif
