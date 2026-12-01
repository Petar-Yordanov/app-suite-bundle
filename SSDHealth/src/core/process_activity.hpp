#pragma once
#include "types.hpp"
#include <chrono>
#include <map>
#include <string_view>

namespace ssd {
// Cumulative lower bound from consecutive valid observations of a live PID + start token.
// Missing processes and invalid intervals never manufacture bytes.
class ProcessActivity {
public:
    void update(std::vector<ProcessIoSnapshot>& processes, std::chrono::steady_clock::time_point now);
    void resetBaselines();
private:
    struct Sample { U64 bytes, observed; std::chrono::steady_clock::time_point at; bool baseline; };
    std::map<std::pair<U64,U64>, Sample> previous_;
};
// Recognize systemd service membership in unified or legacy systemd cgroup data.
// Scope units are not services, and an enclosing user manager is not a service owner.
std::string systemdService(std::string_view cgroups);
}
