#pragma once
#include <optional>
#include <string>
#include <vector>

namespace ssd {
struct ProbeOptions {bool json{false},once{false},watch{false},help{false},groups{false},diagnose{false};unsigned intervalSeconds{4},sampleLimit{0},processLimit{10};};
std::optional<ProbeOptions> parseProbeOptions(const std::vector<std::string>& args,std::string& error);
}
