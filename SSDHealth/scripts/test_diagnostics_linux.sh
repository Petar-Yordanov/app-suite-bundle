#!/usr/bin/env bash
# Runs after scripts/test_core_linux.sh, requires its compiled probe.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
probe=build/core-check/ssdhealth_probe
[[ -x "$probe" ]] || { echo 'Build probe first with scripts/test_core_linux.sh' >&2; exit 2; }
tmp="$(mktemp -d)";trap 'rm -rf "$tmp"' EXIT
SSDHEALTH_DATA_DIR="$tmp/nonexistent" "$probe" --diagnose --json > "$tmp/diagnostics.json"
[[ ! -e "$tmp/nonexistent" ]] || { echo 'Diagnostics unexpectedly created history data' >&2; exit 1; }
SSDHEALTH_DATA_DIR="$tmp/state" "$probe" --once --json --process-limit 0 > "$tmp/all.json"
SSDHEALTH_DATA_DIR="$tmp/state" "$probe" --once --json > "$tmp/default.json"
python3 - "$tmp" <<'PY'
import json, pathlib, sys
folder=pathlib.Path(sys.argv[1])
d=json.loads((folder/'diagnostics.json').read_text())
assert d['platform']=='Linux' and d['architecture'] in ('x86_64','arm64')
assert d['capabilities'] and isinstance(d['elevated'],bool)
a=json.loads((folder/'all.json').read_text())
b=json.loads((folder/'default.json').read_text())
assert a['processesTotal']==a['processesIncluded']==len(a['topProcesses'])
assert b['processesIncluded']==min(b['processesTotal'],10)==len(b['topProcesses'])
print('Diagnostic JSON, no history side effects, and process export limits: passed')
PY
