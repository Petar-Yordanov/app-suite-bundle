#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
mkdir -p build/trace-check
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic -Isrc/core tests/integration/trace_probe.cpp -o build/trace-check/tests
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic -Isrc/core src/cli/trace_linux.cpp -o build/trace-check/ssdhealth_trace
./build/trace-check/tests
./build/trace-check/ssdhealth_trace --block-report < tests/fixtures/linux-block-trace.txt
