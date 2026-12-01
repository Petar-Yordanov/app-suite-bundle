#!/usr/bin/env bash
# Distribute only the independently compiled read-only diagnostic CLI.
set -euo pipefail
if [[ $# -ne 1 ]]; then echo 'Usage: package_linux_cli.sh /absolute/path/ssdhealth_probe' >&2; exit 2; fi
exe="$1"
[[ -f "$exe" && -x "$exe" && "$(basename "$exe")" == 'ssdhealth_probe' ]] || { echo 'Invalid probe executable' >&2; exit 1; }
root="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$root/dist"
folder="$(mktemp -d)"; trap 'rm -rf "$folder"' EXIT
mkdir -p "$folder/ssdhealth-cli/bin"
cp "$exe" "$folder/ssdhealth-cli/bin/ssdhealth_probe"
cat > "$folder/ssdhealth-cli/README.txt" <<'NOTE'
Read-only diagnostic executable. Uses system libraries; inspect ldd output
before deployment. No Qt runtime included. smartctl is optional and must be
installed separately. No hardware compatibility is implied by packaging.
NOTE
tar -C "$folder" -czf "$root/dist/ssdhealth-cli-linux-x86_64.tar.gz" ssdhealth-cli
printf 'Created %s\n' "$root/dist/ssdhealth-cli-linux-x86_64.tar.gz"
