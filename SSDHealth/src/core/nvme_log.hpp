#pragma once
#include "types.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <optional>
namespace ssd {
// No __int128: handles the native NVMe 128-bit little-endian counters on MSVC too.
std::string unsigned128Decimal(const std::uint8_t* littleEndian16);
std::optional<std::string> multiplyDecimal(const std::string& decimal, U64 factor);
// Returns false on truncated logs, and does not populate any metrics in that case.
bool parseNvmeSmartLog(PhysicalDrive&, const std::uint8_t* data, std::size_t length,
                       TimePoint observed, const std::string& source);
}
