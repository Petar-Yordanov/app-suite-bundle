#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
mkdir -p build/group-check
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic -Isrc/core -Isrc/platform/linux \
    src/core/group_io.cpp src/core/health.cpp src/core/json.cpp src/core/nvme_log.cpp src/core/probe_options.cpp \
    src/platform/linux/group_io_linux.cpp src/platform/linux/topology.cpp tests/integration/group_io_probe.cpp \
    -o build/group-check/ssdhealth_group_tests
./build/group-check/ssdhealth_group_tests
