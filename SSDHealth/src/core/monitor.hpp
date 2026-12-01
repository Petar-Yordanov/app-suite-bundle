#pragma once
#include "types.hpp"
#include "sqlite_history.hpp"
#include "process_activity.hpp"
#include "collector_lock.hpp"
#include "group_io.hpp"
#include <filesystem>
#include <map>
#include <chrono>
#include <mutex>
namespace ssd {
class BoundedHistory final:public IHistoryStore {
public:
    explicit BoundedHistory(std::filesystem::path path);
    void append(const HistoryPoint&) override;
    std::vector<HistoryPoint> list() const override;
    void flush() override;
private:
    std::filesystem::path path_;
    std::vector<HistoryPoint> entries_;
    bool dirty_{false};
    void prune();
};
struct AlertSettings {
    int temperatureC{70};
    int sparePercent{10};
    int writeRateMiB{0}; // Zero disables rate alert; OS writes are not NAND wear.
};
class ThresholdAlerts final:public IAlertEngine {
public:
    std::vector<Alert> evaluate(const std::vector<PhysicalDrive>&,TimePoint) override;
    void restore(const std::vector<Alert>& recent);
    void configure(AlertSettings settings) {settings_=settings;}
private:
    std::map<std::string,TimePoint> lastEmitted_;
    AlertSettings settings_;
};
class Monitor {
public:
    explicit Monitor(std::filesystem::path dataDirectory);
    Snapshot collect(bool manualHealthRefresh=false);
    void flush();
    void setAlertSettings(AlertSettings settings);
    void setHistoryRetentionDays(int days);
    void resetSamplingBaselines();
    void setGroupIoEnabled(bool enabled);
private:
    CollectorLock collectorLock_; // acquired before history is opened; destroyed last
    std::unique_ptr<PlatformBackend> backend_;
    std::unique_ptr<SqliteHistory> history_;
    ThresholdAlerts alerts_;
    struct DiskCounterSample {
        std::optional<U64> readBytes,writeBytes;
        std::chrono::steady_clock::time_point at{};
    };
    std::map<std::string,DiskCounterSample> previousDisk_;
    std::map<std::string,double> smoothedDiskWrite_;
    ProcessActivity processActivity_;
    GroupIoActivity groupIoActivity_;
    bool groupIoEnabled_{false};
    std::map<std::string,PhysicalDrive> healthCache_;
    std::vector<Alert> recentAlerts_;
    std::chrono::steady_clock::time_point lastHealthRefresh_{};
    unsigned samples_{0};
    std::string smartctl_;
    std::mutex operationMutex_;
};
}
