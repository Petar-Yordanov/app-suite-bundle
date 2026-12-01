#!/usr/bin/env bash
# Test desktop policies and interprocess collector locking without Qt/SQLite.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
mkdir -p build/desktop-check
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc/core \
    src/core/collector_lock.cpp src/core/probe_options.cpp src/core/desktop_policy.cpp src/core/quiet_hours.cpp \
    tests/integration/desktop_probe.cpp -o build/desktop-check/ssdhealth_desktop_tests
./build/desktop-check/ssdhealth_desktop_tests
