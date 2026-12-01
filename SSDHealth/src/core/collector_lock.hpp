#pragma once
#include <filesystem>
#include <memory>

namespace ssd {
// One active writer/collector per data directory, across processes. The OS
// releases the lock if a process dies. Never delete the lock file while using it.
class CollectorLock {
public:
    explicit CollectorLock(const std::filesystem::path& directory);
    ~CollectorLock();
    CollectorLock(const CollectorLock&)=delete;
    CollectorLock& operator=(const CollectorLock&)=delete;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
