#pragma once
#include <string>
#include <vector>
namespace ssd {
struct ToolResult { bool launched{false}; bool timedOut{false}; int exitCode{-1}; std::string output, error; };
std::string findExecutable(const std::string& name);
ToolResult runTool(const std::string& exe,const std::vector<std::string>& args,int timeoutMs=5000,std::size_t maxOutput=4*1024*1024);
}
