#include "topology.hpp"
#include <sstream>
#include <unordered_set>
#include <algorithm>
namespace ssd::linux_topology {
namespace fs=std::filesystem;
std::string classifyTransport(const std::string& name,const std::string& devicePath){
    if(name.rfind("nvme",0)==0)return "NVMe";
    if(name.rfind("loop",0)==0||name.rfind("zram",0)==0||name.rfind("dm-",0)==0||
       name.rfind("md",0)==0||name.rfind("nbd",0)==0||name.rfind("vd",0)==0)return "Virtual/mapped";
    // sysfs links can describe USB/SATA devices behind a common SCSI layer.
    if(devicePath.find("/usb")!=std::string::npos)return "USB bridge";
    if(devicePath.find("/virtio")!=std::string::npos || devicePath.find("/vmbus/")!=std::string::npos)
        return "Virtual";
    if(devicePath.find("/ata")!=std::string::npos)return "SATA";
    if(devicePath.find("/sas")!=std::string::npos)return "SAS";
    if(name.rfind("sd",0)==0)return "SCSI (transport unknown)";
    return "Other/unknown";
}
std::string decodeMountPath(const std::string& v){
    std::string out;
    for(std::size_t i=0;i<v.size();++i){
        if(v[i]=='\\'&&i+3<v.size()&&v[i+1]>='0'&&v[i+1]<='7'&&v[i+2]>='0'&&v[i+2]<='7'&&v[i+3]>='0'&&v[i+3]<='7'){
            int code=(v[i+1]-'0')*64+(v[i+2]-'0')*8+v[i+3]-'0';
            if(code!=0){out+=static_cast<char>(code);i+=3;continue;}
        }
        out+=v[i];
    }
    return out;
}
std::vector<MountEntry> parseMountInfo(const std::string& content){
    std::vector<MountEntry> out;std::istringstream in(content);std::string line;
    while(std::getline(in,line)){
        auto split=line.find(" - ");if(split==std::string::npos)continue;
        std::string id,parent,major,root,mount,fs,source;
        std::istringstream first(line.substr(0,split)),second(line.substr(split+3));
        if(!(first>>id>>parent>>major>>root>>mount))continue;
        if(!(second>>fs>>source))continue;
        out.push_back({major,decodeMountPath(source),decodeMountPath(mount),fs});
    }
    return out;
}
namespace {
bool ancestor(const fs::path& root,const std::string& node,const std::string& physical,
              unsigned depth,std::unordered_set<std::string>& seen){
    if(node==physical)return true;
    if(!depth||!seen.insert(node).second)return false;
    std::error_code ec;
    auto at=root/node;
    if(!fs::exists(at,ec))return false;
    // For a partition, the real sysfs parent directory is its containing disk.
    if(fs::exists(at/"partition",ec)){
        auto canonical=fs::weakly_canonical(at,ec);
        if(!ec && canonical.has_parent_path()){
            auto parent=canonical.parent_path().filename().string();
            if(parent!=node && ancestor(root,parent,physical,depth-1,seen))return true;
        }
    }
    // Slaves are the lower block devices of dm-crypt/LVM/md/RAID/stacked volumes.
    auto slaves=at/"slaves";
    for(fs::directory_iterator it(slaves,fs::directory_options::skip_permission_denied,ec),end;
        !ec&&it!=end;it.increment(ec)){
        auto child=it->path().filename().string();
        if(ancestor(root,child,physical,depth-1,seen))return true;
    }
    return false;
}
}
bool hasPhysicalAncestor(const fs::path& root,const std::string& node,const std::string& physical,unsigned depth){
    if(node.empty()||physical.empty()||depth==0)return false;
    std::unordered_set<std::string> seen;
    return ancestor(root,node,physical,depth,seen);
}
std::vector<std::string> dependentNodes(const fs::path& root,const std::string& physical){
    std::vector<std::string> out;std::error_code ec;
    for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
        !ec&&it!=end;it.increment(ec)){
        auto name=it->path().filename().string();
        if(hasPhysicalAncestor(root,name,physical))out.push_back(name);
    }
    std::sort(out.begin(),out.end());
    return out;
}
}
