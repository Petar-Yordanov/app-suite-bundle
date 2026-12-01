#!/usr/bin/env bash
set -euo pipefail
xmake f -p linux -a x86_64 -m release -y
xmake -y
xmake run ssdhealth_tests
