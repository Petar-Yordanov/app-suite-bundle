#include "monitor.hpp"
#include "health.hpp"
#include "probe_options.hpp"
#include "diagnostics.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <csignal>

namespace {
volatile std::sig_atomic_t stopRequested=0;
void stopWatching(int){stopRequested=1;}
std::filesystem::path dataDirectory(){
    if(const char* configured=std::getenv("SSDHEALTH_DATA_DIR");configured&&*configured)return configured;
#ifdef _WIN32
    if(const char* local=std::getenv("LOCALAPPDATA");local&&*local)return std::filesystem::path(local)/"SSDHealth";
#elif defined(__APPLE__)
    if(const char* home=std::getenv("HOME");home&&*home)return std::filesystem::path(home)/"Library"/"Application Support"/"SSDHealth";
#else
    if(const char* state=std::getenv("XDG_STATE_HOME");state&&*state)return std::filesystem::path(state)/"ssdhealth";
    if(const char* home=std::getenv("HOME");home&&*home)return std::filesystem::path(home)/".local"/"state"/"ssdhealth";
#endif
    return std::filesystem::temp_directory_path()/"ssdhealth-current-user";
}
std::string quoted(const std::string& text){
    std::string result="\"";
    constexpr char hex[]="0123456789abcdef";
    for(unsigned char c:text){
        if(c=='\"'||c=='\\'){result+='\\';result+=char(c);}
        else if(c<0x20){result+="\\u00";result+=hex[c>>4];result+=hex[c&15];}
        else result+=char(c);
    }
    return result+'"';
}
const char* capability(ssd::CapabilityStatus::State state){
    switch(state){
        case ssd::CapabilityStatus::Supported:return "available";
        case ssd::CapabilityStatus::PermissionDenied:return "permission-denied";
        case ssd::CapabilityStatus::TemporarilyUnavailable:return "unavailable";
        default:return "unsupported";
    }
}
void metricJson(std::ostream& out,const ssd::DriveMetric<double>& metric){
    if(metric.value)out<<std::setprecision(14)<<*metric.value;
    else out<<"null";
}
void metricJson(std::ostream& out,const ssd::DriveMetric<ssd::U64>& metric){
    if(metric.value)out<<quoted(std::to_string(*metric.value));
    else out<<"null";
}
void emitJson(const ssd::Snapshot& snapshot,std::size_t limit){
    std::cout<<"{\n  \"diagnostics\": "<<quoted(snapshot.diagnostics)
             <<",\n  \"unreadableProcesses\": "<<snapshot.unreadableProcesses<<",\n  \"drives\": [\n";
    for(std::size_t i=0;i<snapshot.drives.size();++i){
        const auto& d=snapshot.drives[i];
        std::cout<<"    {\"device\": "<<quoted(d.path)<<", \"model\": "<<quoted(d.model)
                 <<", \"bus\": "<<quoted(d.bus)<<", \"serialMasked\": "<<quoted(ssd::maskSerial(d.serial))
                 <<", \"physical\": "<<(d.physical?"true":"false")
                 <<", \"manufacturerState\": "<<quoted(d.manufacturerState)
                 <<", \"smartCapability\": "<<quoted(capability(d.smartCapability.state))
                 <<", \"smartSource\": "<<quoted(d.smartCapability.source)
                 <<", \"smartDetail\": "<<quoted(d.smartCapability.detail)
                 <<", \"temperatureC\": ";metricJson(std::cout,d.temperatureC);
        std::cout<<", \"osReadBytesPerSecond\": ";metricJson(std::cout,d.diskReadRate);
        std::cout<<", \"osWriteBytesPerSecond\": ";metricJson(std::cout,d.diskWriteRate);
        std::cout<<", \"hostWrittenBytes\": ";
        if(d.hostWrittenExactBytes.value)std::cout<<quoted(*d.hostWrittenExactBytes.value);
        else metricJson(std::cout,d.hostBytesWritten);
        std::cout<<"}"<<(i+1<snapshot.drives.size()?",":"")<<'\n';
    }
    const auto n=limit==0?snapshot.processes.size():std::min<std::size_t>(snapshot.processes.size(),limit);
    std::cout<<"  ],\n  \"processesTotal\": "<<snapshot.processes.size()<<",\n  \"processesIncluded\": "<<n<<",\n  \"topProcesses\": [\n";
    for(std::size_t i=0;i<n;++i){
        const auto& p=snapshot.processes[i];
        std::cout<<"    {\"pid\": "<<p.id.pid<<", \"name\": "<<quoted(p.name)
                 <<", \"writeRateBytesPerSecond\": ";
        if(p.writeRateAvailable)std::cout<<std::setprecision(14)<<p.writeRate;else std::cout<<"null";
        std::cout<<", \"observedWriteBytes\": "<<quoted(std::to_string(p.observedWriteBytes))<<", \"serviceSource\": "<<quoted(p.serviceSource)<<", \"services\": [";
        for(std::size_t j=0;j<p.serviceNames.size();++j){if(j)std::cout<<", ";std::cout<<quoted(p.serviceNames[j]);}
        std::cout<<']';
        std::cout<<"}"<<(i+1<n?",":"")<<'\n';
    }
    std::cout<<"  ],\n  \"groupIo\": {\"capability\": "<<quoted(capability(snapshot.groupIo.capability.state))
             <<", \"source\": "<<quoted(snapshot.groupIo.capability.source)
             <<", \"detail\": "<<quoted(snapshot.groupIo.capability.detail)<<", \"rows\": [";
    for(std::size_t i=0;i<snapshot.groupIo.rows.size();++i){
        const auto& g=snapshot.groupIo.rows[i];if(i)std::cout<<',';
        std::cout<<"\n    {\"group\": "<<quoted(g.group)<<", \"device\": "<<quoted(g.device)
                 <<", \"deviceName\": "<<quoted(g.deviceName)<<", \"readBytes\": "<<quoted(std::to_string(g.readBytes))
                 <<", \"writeBytes\": "<<quoted(std::to_string(g.writeBytes))<<", \"readRateBytesPerSecond\": ";
        if(g.readRate)std::cout<<*g.readRate;else std::cout<<"null";
        std::cout<<", \"writeRateBytesPerSecond\": ";
        if(g.writeRate)std::cout<<*g.writeRate;else std::cout<<"null";
        std::cout<<'}';
    }
    std::cout<<"\n  ]}\n}\n";
}
void emitText(const ssd::Snapshot& s){
    std::cout<<"SSDHealth read-only local probe\n"<<s.diagnostics<<"\n";
    std::cout<<"Disks ("<<s.drives.size()<<"):\n";
    for(const auto& d:s.drives){
        std::cout<<" - "<<d.path<<" / "<<d.model<<" / "<<d.bus<<"\n"
                 <<"   Health: "<<d.manufacturerState<<"; SMART: "<<capability(d.smartCapability.state)
                 <<" ("<<d.smartCapability.source<<")";
        if(!d.smartCapability.detail.empty())std::cout<<"; "<<d.smartCapability.detail;
        std::cout<<"\n   Temperature: ";
        if(d.temperatureC.value)std::cout<<*d.temperatureC.value<<" C";else std::cout<<"unknown";
        std::cout<<"; OS writes: ";
        if(d.diskWriteRate.value)std::cout<<std::fixed<<std::setprecision(1)<<*d.diskWriteRate.value<<" B/s";else std::cout<<"unknown";
        std::cout<<"; OS reads: ";
        if(d.diskReadRate.value)std::cout<<std::fixed<<std::setprecision(1)<<*d.diskReadRate.value<<" B/s";else std::cout<<"unknown";
        std::cout<<'\n';
    }
    std::cout<<"Observed processes: "<<s.processes.size()<<"; inaccessible/vanished: "<<s.unreadableProcesses<<"\n";
    for(std::size_t i=0;i<std::min<std::size_t>(s.processes.size(),8);++i){
        const auto& p=s.processes[i];
        std::cout<<" - PID "<<p.id.pid<<" "<<p.name<<": ";
        if(p.writeRateAvailable)std::cout<<std::fixed<<std::setprecision(1)<<p.writeRate<<" B/s";
        else std::cout<<"rate unavailable";
        std::cout<<"; observed "<<p.observedWriteBytes<<" B";
        if(!p.serviceNames.empty()){
            std::cout<<"; service membership: ";
            for(std::size_t j=0;j<p.serviceNames.size();++j){if(j)std::cout<<", ";std::cout<<p.serviceNames[j];}
        }
        std::cout<<'\n';
    }
    std::cout<<"Process I/O is not physical NAND wear or verified per-disk/per-service attribution.\n";
    std::cout<<"Service-device I/O: "<<capability(s.groupIo.capability.state)<<" — "<<s.groupIo.capability.detail<<'\n';
    for(std::size_t i=0;i<std::min<std::size_t>(s.groupIo.rows.size(),15);++i){
        const auto& g=s.groupIo.rows[i];std::cout<<" - "<<g.group<<" / "<<g.device<<" "<<g.deviceName<<": ";
        if(g.writeRate)std::cout<<*g.writeRate<<" B/s";else std::cout<<"rate unavailable";
        std::cout<<"; cumulative "<<g.writeBytes<<" B written\n";
    }
    if(s.groupIo.rows.size()>15)std::cout<<"More group rows available via --json.\n";
}
}
int main(int argc,char** argv){
    std::vector<std::string> arguments;for(int i=1;i<argc;++i)arguments.emplace_back(argv[i]);
    std::string error;auto options=ssd::parseProbeOptions(arguments,error);
    if(!options){std::cerr<<error<<'\n';return 2;}
    if(options->help){
        std::cout<<"ssdhealth_probe [--json] [--once] [--groups] [--process-limit N]\nssdhealth_probe --diagnose [--json]\nssdhealth_probe --watch [--interval SECONDS] [--samples COUNT]\n"
                    "--groups enables optional Linux cgroup v2 service-device I/O accounting.\n"
                    "--process-limit 0 includes all processes (default 10); JSON reports total and included counts.\n"
                    "--diagnose reports local capabilities without opening the history database.\n"
                    "Two samples (default) enable rates. --once reads a single snapshot.\n"
                    "--watch collects continuously until Ctrl+C or the specified sample count; local history only.\n";
        return 0;
    }
    try {
        if(options->diagnose){
            const auto report=ssd::collectDiagnostics();
            if(options->json)std::cout<<ssd::diagnosticsJson(report)<<"\n";
            else std::cout<<ssd::diagnosticsText(report);
            return 0;
        }
        if(options->watch){
            std::signal(SIGINT,stopWatching);std::signal(SIGTERM,stopWatching);
            ssd::Monitor monitor(dataDirectory());
            std::cout<<"SSDHealth foreground collector started ("<<options->intervalSeconds<<" seconds; Ctrl+C to stop).\n"<<std::flush;
            std::uint64_t samples=0;
            while(!stopRequested&&(!options->sampleLimit||samples<options->sampleLimit)){
                auto snapshot=monitor.collect(samples==0);++samples;
                if(samples==1)std::cout<<"Visible drives: "<<snapshot.drives.size()<<"; readable processes: "<<snapshot.processes.size()<<'\n';
                for(const auto& alert:snapshot.newAlerts)std::cout<<alert.severity<<": "<<alert.title<<" — "<<alert.device<<'\n';
                std::cout<<std::flush;
                if(options->sampleLimit&&samples>=options->sampleLimit)break;
                const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(options->intervalSeconds);
                while(!stopRequested&&std::chrono::steady_clock::now()<deadline)std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            monitor.flush();std::cout<<"Collector stopped after "<<samples<<" samples. History flushed.\n";return 0;
        }
        ssd::Monitor monitor(dataDirectory());
        monitor.setGroupIoEnabled(options->groups);
        auto result=monitor.collect(true);
        if(!options->once){std::this_thread::sleep_for(std::chrono::milliseconds(1200));result=monitor.collect(false);}
        if(options->json)emitJson(result,options->processLimit);else emitText(result);
        monitor.flush();
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"SSDHealth probe failed: "<<error.what()<<'\n';return 1;
    }
}
