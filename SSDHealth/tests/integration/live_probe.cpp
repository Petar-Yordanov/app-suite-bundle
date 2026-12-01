#include "monitor.hpp"
#include <iostream>
#include <thread>
#include <chrono>
int main(){
    ssd::Monitor m(std::filesystem::temp_directory_path()/"ssdhealth-probe");
    auto initial=m.collect(false);
    std::this_thread::sleep_for(std::chrono::milliseconds(1200));
    auto second=m.collect(false);
    std::cout<<"Provider: "<<second.diagnostics<<"\n";
    std::cout<<"Drives: "<<second.drives.size()<<", readable processes: "<<second.processes.size()<<", denied: "<<second.unreadableProcesses<<"\n";
    for(const auto& drive:second.drives){
        std::cout<<"* "<<drive.path<<" ["<<drive.bus<<"] "<<drive.model
                 <<" physical="<<(drive.physical?"yes":"no")
                 <<" diskIoAvailable="<<(drive.diskWriteBytes.available()?"yes":"no")
                 <<" smartAvailable="<<(drive.smartCapability.state==ssd::CapabilityStatus::Supported?"yes":"no")<<"\n";
    }
    for(std::size_t i=0;i<std::min<std::size_t>(second.processes.size(),5);++i){
        const auto& p=second.processes[i];
        std::cout<<"  writer: "<<p.name<<" pid="<<p.id.pid<<" writeBytesPerSec="<<p.writeRate<<"\n";
    }
    m.flush();
    return 0;
}
