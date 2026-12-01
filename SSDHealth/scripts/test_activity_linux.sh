#!/usr/bin/env bash
# Independently validate process activity without requiring SQLite, Qt or Xmake.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
mkdir -p build/activity-check
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc/core -Isrc/platform/linux \
    src/core/process_activity.cpp src/core/health.cpp src/core/json.cpp src/core/nvme_log.cpp \
    src/core/group_io.cpp src/platform/linux/group_io_linux.cpp \
    src/platform/linux/backend.cpp src/platform/linux/topology.cpp tests/integration/process_activity_probe.cpp \
    -o build/activity-check/ssdhealth_activity_tests
./build/activity-check/ssdhealth_activity_tests
