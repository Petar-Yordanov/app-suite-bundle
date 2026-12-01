#pragma once
#include <string>
#include <vector>
namespace ssd {
struct DiagnosticItem { std::string name, status, detail; };
struct DiagnosticReport { std::string platform, architecture; bool elevated{false}; std::vector<DiagnosticItem> capabilities; };
DiagnosticReport collectDiagnostics();
std::string diagnosticsJson(const DiagnosticReport& report);
std::string diagnosticsText(const DiagnosticReport& report);
}
