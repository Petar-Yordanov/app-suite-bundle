#!/usr/bin/env bash
set -euo pipefail
xmake f -p macosx -a arm64 -m release -y
xmake -y
xmake run ssdhealth_tests
