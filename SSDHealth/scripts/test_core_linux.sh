#!/usr/bin/env bash
# Portable Linux verification fallback when Xmake/Qt are unavailable.
# Build shared core objects once, then link unit tests, live probe, CLI.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
mkdir -p build/core-check/obj
: "${CXX:=c++}"
flags=(-std=c++20 -Wall -Wextra -Wpedantic -O0 -pthread -Isrc/core -Isrc/platform/linux)
common=()
for source in src/core/*.cpp src/platform/linux/*.cpp; do
    target="build/core-check/obj/${source//\//_}.o"
    "$CXX" "${flags[@]}" -c "$source" -o "$target"
    common+=("$target")
done
for entry in tests/unit/test_main.cpp tests/integration/live_probe.cpp src/cli/probe.cpp; do
    object="build/core-check/obj/${entry//\//_}.o"
    "$CXX" "${flags[@]}" -c "$entry" -o "$object"
    case "$entry" in
        tests/unit/*) binary=ssdhealth_tests ;;
        tests/integration/*) binary=live_probe ;;
        src/cli/*) binary=ssdhealth_probe ;;
    esac
    "$CXX" -pthread "${common[@]}" "$object" -lsqlite3 -o "build/core-check/$binary"
done
./build/core-check/ssdhealth_tests
./build/core-check/live_probe
SSDHEALTH_DATA_DIR="${TMPDIR:-/tmp}/ssdhealth-core-probe-$(id -u)" ./build/core-check/ssdhealth_probe --once
