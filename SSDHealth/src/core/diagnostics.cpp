#include "diagnostics.hpp"
#include "tool.hpp"
#include <filesystem>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif
namespace ssd {
namespace {
std::string jsonString(const std::string& value){
    std::string out="\"";
    constexpr char hex[]="0123456789abcdef";
    for(unsigned char c:value){
        if(c=='"'||c=='\\'){out+='\\';out+=static_cast<char>(c);}
        else if(c<0x20){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}
        else out+=static_cast<char>(c);
    }
    return out+'"';
}
void addTool(DiagnosticReport& report,const char* name){
    const auto path=findExecutable(name);
    // Deliberately do not export executable paths: home directories and user
    // names may be embedded in them. Tool presence does not imply permissions.
    report.capabilities.push_back({name,path.empty()?"unavailable":"installed",
        path.empty()?"Optional tool not found on PATH":"Detected on PATH; runtime/device access not verified"});
}
}
DiagnosticReport collectDiagnostics(){
    DiagnosticReport result;
#if defined(_WIN32)
    result.platform="Windows";
    BOOL isAdmin=FALSE;SID_IDENTIFIER_AUTHORITY authority=SECURITY_NT_AUTHORITY;PSID group=nullptr;
    if(AllocateAndInitializeSid(&authority,2,SECURITY_BUILTIN_DOMAIN_RID,DOMAIN_ALIAS_RID_ADMINS,0,0,0,0,0,0,&group)){
        CheckTokenMembership(nullptr,group,&isAdmin);FreeSid(group);
    }
    result.elevated=isAdmin!=FALSE;
    result.capabilities.push_back({"process-io","available","Windows process I/O counters; protected processes may be inaccessible"});
    result.capabilities.push_back({"disk-tracing","requires-permission","ETW kernel tracing requires a separately elevated trace-only process"});
#elif defined(__APPLE__)
    result.platform="macOS";result.elevated=geteuid()==0;
    result.capabilities.push_back({"process-io","limited","libproc process I/O access depends on OS permissions"});
    result.capabilities.push_back({"internal-smart","limited","Apple Silicon internal SSD wear metrics may be unavailable"});
#else
    result.platform="Linux";result.elevated=geteuid()==0;
    struct utsname u{};
    if(uname(&u)==0)result.capabilities.push_back({"kernel","available",u.release});
    const bool proc=std::filesystem::exists("/proc/self/io");
    result.capabilities.push_back({"process-io",proc?"available":"unavailable",proc?"/proc/self/io exists; other processes may be denied":"/proc/self/io unavailable"});
    const bool block=std::filesystem::exists("/sys/block");
    result.capabilities.push_back({"block-inventory",block?"available":"unavailable",block?"/sys/block exists":"/sys/block unavailable"});
    const bool cgroup=std::filesystem::exists("/sys/fs/cgroup/cgroup.controllers");
    result.capabilities.push_back({"cgroup-v2",cgroup?"detected":"unavailable",cgroup?"cgroup v2 root detected; io.stat access not guaranteed":"cgroup v2 root not detected"});
#endif
#if defined(__x86_64__) || defined(_M_X64)
    result.architecture="x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    result.architecture="arm64";
#else
    result.architecture="other";
#endif
    addTool(result,"smartctl");
#if defined(__linux__)
    addTool(result,"bpftrace");
#endif
    return result;
}
std::string diagnosticsJson(const DiagnosticReport& r){
    std::ostringstream out;
    out<<"{\"platform\":"<<jsonString(r.platform)<<",\"architecture\":"<<jsonString(r.architecture)
       <<",\"elevated\":"<<(r.elevated?"true":"false")<<",\"capabilities\":[";
    for(std::size_t i=0;i<r.capabilities.size();++i){
        const auto& c=r.capabilities[i];if(i)out<<',';
        out<<"{\"name\":"<<jsonString(c.name)<<",\"status\":"<<jsonString(c.status)
           <<",\"detail\":"<<jsonString(c.detail)<<'}';
    }
    out<<"]}";return out.str();
}
std::string diagnosticsText(const DiagnosticReport& r){
    std::ostringstream out;
    out<<"SSDHealth local capability diagnostics\nOS: "<<r.platform<<" ("<<r.architecture<<")\nElevated: "<<(r.elevated?"yes":"no")<<'\n';
    for(const auto& c:r.capabilities)out<<c.name<<": "<<c.status<<" — "<<c.detail<<'\n';
    out<<"Capabilities are not proof of physical SSD access or complete process attribution.\n";
    return out.str();
}
}
