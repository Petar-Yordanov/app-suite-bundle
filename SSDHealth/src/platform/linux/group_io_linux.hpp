#pragma once
#include "types.hpp"
#include <filesystem>
namespace ssd {
// Read-only collector. Explicit roots make fixture testing possible.
GroupIoResult readLinuxGroupIo(const std::filesystem::path& cgroupRoot,const std::filesystem::path& sysDevBlock);
GroupIoResult liveLinuxGroupIo();
}
