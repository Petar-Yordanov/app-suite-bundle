#pragma once
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ssd {
using U64 = std::uint64_t;
using Clock = std::chrono::system_clock;
using TimePoint = Clock::time_point;

struct CapabilityStatus {
    enum State { Supported, Unsupported, PermissionDenied, TemporarilyUnavailable } state{Unsupported};
    std::string source;
    std::string detail;
};
template<typename T> struct DriveMetric {
    std::optional<T> value;
    std::string source;
    TimePoint observed{};
    std::string note;
    bool available() const { return value.has_value(); }
};
struct DriveId { std::string stable; bool operator==(const DriveId&) const = default; };
struct LogicalVolume { std::string device; std::string mount; std::string filesystem; };
struct PhysicalDrive {
    DriveId id;
    std::string path, model, serial, firmware, bus;
    U64 capacityBytes{0};
    bool physical{true};
    bool removable{false};
    std::vector<LogicalVolume> volumes;
    CapabilityStatus smartCapability;
    DriveMetric<double> temperatureC;
    DriveMetric<U64> hostBytesWritten;
    DriveMetric<U64> hostBytesRead;
    DriveMetric<std::string> hostWrittenExactBytes, hostReadExactBytes;
    DriveMetric<U64> powerOnHours;
    DriveMetric<U64> mediaErrors;
    DriveMetric<U64> unsafeShutdowns;
    DriveMetric<U64> availableSparePercent;
    DriveMetric<U64> availableSpareThresholdPercent;
    DriveMetric<U64> percentageUsed;
    DriveMetric<U64> criticalWarning;
    DriveMetric<U64> diskReadBytes;
    DriveMetric<U64> diskWriteBytes;
    DriveMetric<double> diskWriteRate;
    DriveMetric<double> diskReadRate;
    DriveMetric<double> diskWriteRateSmoothed;
    std::string manufacturerState{"Unknown"};
    std::string smartError;
};
struct ProcessId {
    U64 pid{0}, startToken{0};
    bool operator==(const ProcessId&) const = default;
};
struct ProcessIoSnapshot {
    ProcessId id;
    U64 parentPid{0}, readBytes{0}, writeBytes{0};
    double writeRate{0};
    bool writeRateAvailable{false};
    U64 observedWriteBytes{0};
    U64 treeWriteBytes{0};
    double treeWriteRate{0};
    bool treeWriteRateAvailable{false};
    unsigned treeProcessCount{1};
    std::string name, executable;
    std::vector<std::string> serviceNames;
    std::string serviceSource;
    bool readable{true};
    std::string explanation;
};
struct WriteActivitySample {
    DriveId drive;
    TimePoint observed{};
    U64 readBytes{0}, writeBytes{0};
    double readBytesPerSecond{0}, writeBytesPerSecond{0};
};
struct HealthSnapshot { PhysicalDrive drive; TimePoint observed{}; };
struct Alert {
    std::string key, device, title, detail, severity;
    TimePoint observed{};
};
struct HistoryPoint { TimePoint time{}; std::string driveId; double writeBytesPerSecond{0}; std::string resolution{"raw"}; };
struct GroupIoSample {
    std::string group,groupIdentity,device,deviceIdentity,deviceName;
    U64 readBytes{},writeBytes{};
    std::optional<double> readRate,writeRate;
};
struct GroupIoResult {
    CapabilityStatus capability{CapabilityStatus::Unsupported,"cgroup v2 io.stat","Not supported on this platform"};
    std::vector<GroupIoSample> rows;
};
struct Snapshot {
    TimePoint observed{};
    std::vector<PhysicalDrive> drives;
    std::vector<ProcessIoSnapshot> processes;
    GroupIoResult groupIo;
    std::vector<Alert> alerts;
    std::vector<Alert> newAlerts; // emitted by this collection only; never replay stored alerts
    std::vector<HistoryPoint> history;
    std::string diagnostics;
    unsigned unreadableProcesses{0};
};
class IDriveEnumerator { public: virtual ~IDriveEnumerator()=default; virtual std::vector<PhysicalDrive> enumerate()=0; };
class IHealthProvider { public: virtual ~IHealthProvider()=default; virtual void populateHealth(PhysicalDrive&)=0; };
class IProcessIoProvider { public: virtual ~IProcessIoProvider()=default; virtual std::vector<ProcessIoSnapshot> processes(unsigned& unreadable)=0; };
class IPhysicalDiskIoProvider { public: virtual ~IPhysicalDiskIoProvider()=default; virtual void populateCounters(PhysicalDrive&)=0; };
class IStorageTopologyProvider { public: virtual ~IStorageTopologyProvider()=default; virtual void populateVolumes(PhysicalDrive&)=0; };
class IHistoryStore { public: virtual ~IHistoryStore()=default; virtual void append(const HistoryPoint&)=0; virtual std::vector<HistoryPoint> list() const=0; virtual void flush()=0; };
class IAlertEngine { public: virtual ~IAlertEngine()=default; virtual std::vector<Alert> evaluate(const std::vector<PhysicalDrive>&,TimePoint)=0; };
class PlatformBackend: public IDriveEnumerator, public IProcessIoProvider, public IPhysicalDiskIoProvider, public IStorageTopologyProvider {
public:
    virtual std::string platformDiagnostics() const=0;
    virtual GroupIoResult groupIo(){return {};}
    // Optional native read-only controller health query, never a substitute for unsupported state.
    virtual bool populateNativeHealth(PhysicalDrive&) { return false; }
};
std::unique_ptr<PlatformBackend> makePlatformBackend();
}
