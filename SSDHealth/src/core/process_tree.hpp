#pragma once
#include "types.hpp"
namespace ssd {
// Aggregates *currently observable* descendants, not historical descendants that exited.
// Parent must not have a later start token than its child (PID reuse protection).
void aggregateProcessTree(std::vector<ProcessIoSnapshot>& processes);
}
