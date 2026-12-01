#include "process_activity.hpp"
#include "health.hpp"
#include <limits>
#include <algorithm>

namespace ssd {
void ProcessActivity::resetBaselines(){
    for(auto& [key,sample]:previous_)sample.baseline=false;
}
void ProcessActivity::update(std::vector<ProcessIoSnapshot>& processes,std::chrono::steady_clock::time_point now){
    decltype(previous_) next;
    for(auto& p:processes){
        p.writeRate=0;p.writeRateAvailable=false;p.observedWriteBytes=0;
        if(!p.readable)continue;
        auto key=std::make_pair(p.id.pid,p.id.startToken);
        if(auto it=previous_.find(key);it!=previous_.end()){
            p.observedWriteBytes=it->second.observed;
            if(it->second.baseline){
                auto elapsed=std::chrono::duration<double>(now-it->second.at).count();
                if(auto rate=counterRate(it->second.bytes,p.writeBytes,elapsed)){
                    p.writeRate=*rate;p.writeRateAvailable=true;
                    auto delta=p.writeBytes-it->second.bytes;
                    p.observedWriteBytes+=std::min(delta,std::numeric_limits<U64>::max()-p.observedWriteBytes);
                }
            }
        }
        next[key]={p.writeBytes,p.observedWriteBytes,now,true};
    }
    previous_=std::move(next);
}
std::string systemdService(std::string_view cgroups){
    if(cgroups.size()>65536)return {};
    while(!cgroups.empty()){
        auto end=cgroups.find('\n');auto line=cgroups.substr(0,end);
        cgroups=end==std::string_view::npos?std::string_view{}:cgroups.substr(end+1);
        auto first=line.find(':');if(first==std::string_view::npos)continue;
        auto second=line.find(':',first+1);if(second==std::string_view::npos)continue;
        auto hierarchy=line.substr(0,first),controller=line.substr(first+1,second-first-1);
        if(!(hierarchy=="0"&&controller.empty())&&controller!="name=systemd")continue;
        auto path=line.substr(second+1);if(path.empty()||path.front()!='/')continue;
        std::string_view unit;
        while(!path.empty()){
            auto slash=path.find('/');auto part=path.substr(0,slash);
            path=slash==std::string_view::npos?std::string_view{}:path.substr(slash+1);
            if(part.ends_with(".service")||part.ends_with(".scope"))unit=part;
        }
        if(unit.size()>8&&unit.size()<=255&&unit.ends_with(".service")&& !unit.starts_with("user@")&&
            unit.find_first_of("\r\t\0",0,3)==std::string_view::npos)return std::string(unit);
    }
    return {};
}
}
