#pragma once
#include "types.hpp"
#include <filesystem>
#include <vector>
#include <string>
struct sqlite3;

namespace ssd {
// SQLite history: bounded, transactional, local-only. No database writes occur
// until flush() (or destruction); WAL is checkpointed opportunistically.
class SqliteHistory final : public IHistoryStore {
public:
    explicit SqliteHistory(const std::filesystem::path& file);
    ~SqliteHistory() override;
    SqliteHistory(const SqliteHistory&)=delete;
    SqliteHistory& operator=(const SqliteHistory&)=delete;
    void append(const HistoryPoint&) override;
    std::vector<HistoryPoint> list() const override;
    void flush() override;
    void setRetentionDays(int days) noexcept;
    int retentionDays() const noexcept { return retentionDays_; }
    void appendAlert(const Alert&);
    std::vector<Alert> recentAlerts(std::size_t maxCount=100) const;
    void appendHealth(const PhysicalDrive&, TimePoint);
    void appendProcesses(const std::vector<ProcessIoSnapshot>&, TimePoint, std::size_t maxCount=10);
    std::string schemaVersion() const;
private:
    sqlite3* db_{nullptr};
    int retentionDays_{7};
    std::vector<HistoryPoint> pendingHistory_;
    std::vector<Alert> pendingAlerts_;
    struct HealthRow { std::int64_t ms; std::string drive, metric, value, source, note; };
    struct ProcessRow { std::int64_t ms; ProcessId id; std::string name; U64 writeBytes; double writeRate; };
    std::vector<HealthRow> pendingHealth_;
    std::vector<ProcessRow> pendingProcess_;
    void exec(const char* statement) const;
};
}
