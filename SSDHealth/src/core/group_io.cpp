#include "group_io.hpp"
#include "health.hpp"
#include <algorithm>
#include <charconv>
#include <sstream>
#include <set>

namespace ssd {
namespace {
std::optional<U64> number(std::string_view s){
    U64 n{};auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),n);
    if(s.empty()||e!=std::errc{}||p!=s.data()+s.size())return {};
    return n;
}
std::optional<std::string> deviceId(std::string_view text){
    auto sep=text.find(':');if(sep==std::string_view::npos)return {};
    auto major=number(text.substr(0,sep)),minor=number(text.substr(sep+1));
    if(!major||!minor||*major>0xffffffffULL||*minor>0xffffffffULL)return {};
    return std::to_string(*major)+":"+std::to_string(*minor);
}
}
std::optional<std::vector<GroupIoCounter>> parseGroupIoStat(std::string_view content){
    if(content.size()>1024*1024)return {};
    std::vector<GroupIoCounter> out;std::set<std::string> seen;
    std::istringstream input{std::string(content)};std::string line;
    while(std::getline(input,line)){
        if(line.size()>4096)return {};
        std::istringstream fields(line);std::string token;
        if(!(fields>>token))continue;
        auto device=deviceId(token);if(!device)return {};
        std::optional<U64> r,w;bool invalid=false;
        while(fields>>token){
            auto eq=token.find('=');if(eq==std::string::npos)continue;
            auto key=token.substr(0,eq);if(key!="rbytes"&&key!="wbytes")continue;
            auto n=number(std::string_view(token).substr(eq+1));
            auto& dest=key=="rbytes"?r:w;if(!n||dest){invalid=true;break;}dest=n;
        }
        if(invalid||!r||!w)return {};
        if(!seen.insert(*device).second)return {};
        out.push_back({*device,*r,*w});if(out.size()>4096)return {};
    }
    return out;
}
bool isServiceGroup(std::string_view name) noexcept{
    return name.size()>8&&name.size()<=255&&name.ends_with(".service")&&!name.starts_with("user@")&&name.find('/')==std::string_view::npos;
}
void GroupIoActivity::update(std::vector<GroupIoSample>& rows,std::chrono::steady_clock::time_point tick){
    decltype(previous_) next;
    for(auto& row:rows){
        row.readRate.reset();row.writeRate.reset();
        auto key=std::make_tuple(row.group,row.groupIdentity,row.device,row.deviceIdentity);
        if(!row.groupIdentity.empty()&&!row.deviceIdentity.empty()){
            if(auto it=previous_.find(key);it!=previous_.end()){
                auto seconds=std::chrono::duration<double>(tick-it->second.at).count();
                row.readRate=counterRate(it->second.read,row.readBytes,seconds);
                row.writeRate=counterRate(it->second.write,row.writeBytes,seconds);
            }
            next[key]={row.readBytes,row.writeBytes,tick};
        }
    }
    previous_=std::move(next);
}
}
