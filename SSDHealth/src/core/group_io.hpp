#pragma once
#include "types.hpp"
#include <map>
#include <string_view>
#include <tuple>

namespace ssd {
struct GroupIoCounter {std::string device;U64 readBytes{},writeBytes{};};
std::optional<std::vector<GroupIoCounter>> parseGroupIoStat(std::string_view content);
bool isServiceGroup(std::string_view name) noexcept;
class GroupIoActivity {
public:
    void update(std::vector<GroupIoSample>& rows,std::chrono::steady_clock::time_point tick);
    void reset(){previous_.clear();}
private:
    struct Previous {U64 read{},write{};std::chrono::steady_clock::time_point at;};
    std::map<std::tuple<std::string,std::string,std::string,std::string>,Previous> previous_;
};
}
