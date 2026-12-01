#include "group_io_linux.hpp"
#include "probe_options.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <unistd.h>
namespace fs=std::filesystem;
int passed=0,failed=0;
#define CHECK(test) do {if(!(test)){std::cerr<<"FAIL "<<__LINE__<<" "<<#test<<'\n';++failed;}else ++passed;}while(false)
#include "../unit/group_io_checks.hpp"
int main(){
    using namespace ssd;
    checkGroupIo();
    auto base=fs::temp_directory_path()/"ssdhealth-group-XXXXXX";
    auto name=base.string();if(!mkdtemp(name.data()))return 2;base=name;
    struct Cleanup {fs::path path;~Cleanup(){std::error_code ec;fs::remove_all(path,ec);}} cleanup{base};
    const auto root=base/"cgroup",devices=base/"devices",disk=base/"block"/"sda";
    fs::create_directories(disk);fs::create_directories(devices);
    fs::create_directory_symlink(disk,devices/"8:0");
    auto group=[&](const std::string& name,const std::string& contents){
        auto dir=root/name;fs::create_directories(dir);std::ofstream(dir/"io.stat")<<contents;
    };
    group("system.slice/a.service","8:0 rbytes=100 wbytes=200\n");
    group("system.slice/a.service/b.service","8:0 rbytes=75 wbytes=100\n");
    group("user.slice/user@1000.service","8:0 rbytes=10 wbytes=20\n");
    group("app.scope","8:0 rbytes=10 wbytes=20\n");
    group("system.slice/malformed.service","8:0 invalid\n");
    group("system.slice/unknown.service","259:2 rbytes=1 wbytes=2\n");
    fs::create_directory_symlink(root/"system.slice",root/"alias.service");
    auto result=readLinuxGroupIo(root,devices);
    CHECK(result.capability.state==CapabilityStatus::Supported);
    CHECK(result.rows.size()==3);
    CHECK(result.capability.detail.find("unavailable: 1")!=std::string::npos);
    for(const auto& row:result.rows){
        CHECK(!row.groupIdentity.empty());
        if(row.device=="8:0"){CHECK(row.deviceName=="sda"&&!row.deviceIdentity.empty());}
        else CHECK(row.deviceIdentity.empty());
    }
    CHECK(readLinuxGroupIo(base/"missing",devices).capability.state==CapabilityStatus::Unsupported);
    std::string error;auto opts=parseProbeOptions({"--groups","--json"},error);
    CHECK(opts&&opts->groups&&opts->json);CHECK(!parseProbeOptions({"--groups","--watch"},error));
    auto live=liveLinuxGroupIo();std::cout<<"Live capability: "<<live.capability.detail<<'\n';CHECK(!live.capability.detail.empty());
    std::cout<<passed<<" passed, "<<failed<<" failed\n";return failed?1:0;
}
