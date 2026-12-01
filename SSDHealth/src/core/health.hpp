#pragma once
#include "types.hpp"
#include "json.hpp"
namespace ssd {
struct HealthParseResult { bool hasUsefulData{false}; std::string error; };
HealthParseResult parseSmartctl(PhysicalDrive& drive,const json::Value& root,TimePoint observed);
std::string maskSerial(const std::string& s);
std::optional<U64> safeMultiply(U64 a,U64 b);
std::optional<double> smoothRate(std::optional<double> previous, double current, double alpha=0.35);
std::optional<double> counterRate(std::optional<U64> previous,U64 current,double elapsedSeconds);
}
