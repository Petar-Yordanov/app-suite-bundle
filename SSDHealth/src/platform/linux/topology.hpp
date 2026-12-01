#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace ssd::linux_topology {
struct MountEntry {std::string majorMinor, source, mount, filesystem;};
std::vector<MountEntry> parseMountInfo(const std::string& content);
std::string decodeMountPath(const std::string& encoded);
// Best-effort transport classification from kernel block name + device sysfs path.
// This never asserts that an ambiguous SCSI device is SATA or a consumer SSD.
std::string classifyTransport(const std::string& name, const std::string& sysDevicePath);
// Resolve partitions, dm-crypt, LVM and md RAID to a given physical block node.
// The sysClassBlock parameter makes this testable against fixture trees.
bool hasPhysicalAncestor(const std::filesystem::path& sysClassBlock,
                         const std::string& node,const std::string& physical,
                         unsigned maxDepth=20);
std::vector<std::string> dependentNodes(const std::filesystem::path& sysClassBlock,
                                        const std::string& physical);
}
