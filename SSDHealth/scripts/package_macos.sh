#!/usr/bin/env bash
# Stage a built .app with Qt plugins; signing/notarization are separate steps.
set -euo pipefail
if [[ $# -ne 2 ]]; then echo 'Usage: package_macos.sh /path/SSDHealth.app /path/macdeployqt' >&2; exit 2; fi
app="$1"; deploy="$2"
[[ -d "$app" && "$(basename "$app")" == 'SSDHealth.app' ]] || { echo 'SSDHealth.app missing' >&2; exit 1; }
[[ -x "$deploy" && "$(basename "$deploy")" == 'macdeployqt' ]] || { echo 'macdeployqt missing' >&2; exit 1; }
root="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$root/dist"
rm -rf "$root/dist/SSDHealth.app"
cp -R "$app" "$root/dist/SSDHealth.app"
"$deploy" "$root/dist/SSDHealth.app" -qmldir="$root/src/qml" -qmldir="$root/../SharedUI"
echo 'Unsigned staging complete; test on clean Apple Silicon macOS before distribution.'
