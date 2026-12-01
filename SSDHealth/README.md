## v0.10.0 diagnostics consistency

Both `SSDHealth --diagnose --json` (Qt executable) and `ssdhealth_probe --diagnose --json` (CLI) use the same read-only capability-report provider and do not construct a Monitor or create SQLite history. `SSDHealth --diagnose` prints a human-readable report; `--json` alone is an error. The Qt executable path remains uncompiled on Windows/macOS/Linux in this environment.

### Windows 11 x64 PowerShell (from extracted `SSDHealth` directory)

```powershell
xmake f -p windows -a x64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe --diagnose --json
xmake run SSDHealth --diagnose --json
xmake run SSDHealth
```

Use `xmake run ssdhealth_probe --once --json --process-limit 0` for a full process snapshot. Do not run the GUI elevated for normal monitoring.

# SSDHealth 0.9.0 (source development build)

Local-only, **read-only** SSD SMART/health and operating-system write-activity monitor. C++20, Qt Quick/QML 6.9.1, Xmake. Targets **Windows 11 x64**, **Linux x86_64** and **macOS Apple Silicon ARM64**. This project is separate from the file/archiver software projects.

> **Verification limitation:** The Linux core and CLI compile and run here with SQLite, including 296 core assertions and live device/process probes. Qt/Xmake, Windows and macOS native builds, physical SSD health reads, and deployment packages remain unverified. This is not a production-verified desktop release. See [TODO.md](TODO.md) and [docs/VERIFICATION.md](docs/VERIFICATION.md).

## What is actually implemented

- Linux: sysfs physical/virtual SSD-oriented block inventory (including best-effort SATA/USB/virtio transport distinction) and drive-level OS disk counters; mounted partitions and device-mapper, dm-crypt, LVM and md/RAID backing-device topology using sysfs `slaves` and `/proc/self/mountinfo` major:minor IDs; process write/read counters from `/proc/PID/io`. Permission-limited and disappeared processes are counted separately.
- Windows: physical disk inventory, volume extents, disk-performance counters, `GetProcessIoCounters` process I/O, and a **read-only native NVMe SMART Get Log Page** fallback via documented `IOCTL_STORAGE_QUERY_PROPERTY` and `StorageDeviceProtocolSpecificProperty`. Authored, **not compiled or hardware-tested**.
- macOS: IOKit whole-media inventory, libproc per-process counters and opportunistic IOBlockStorageDriver read/write statistics. Not all Apple Silicon/internal SSDs expose these counters; APFS topology is incomplete. Authored, **not compiled or hardware-tested**.
- All platforms: optional external **smartctl** JSON, with bounded output, timeout, direct argument execution (no shell), smartctl exit-bitmask semantics, explicit unavailable/permission states and no auto elevation. It is **not bundled**. Native fallback currently covers NVMe on Linux/Windows, not general SATA/USB/RAID SMART.
- SMART/NVMe parser: explicit disabled/unsupported/partial SMART states (including synthetic USB and Apple-like fixture cases), capacity and rate units, 512,000 bytes per NVMe data unit, 128-bit counter conversion without nonportable compiler extensions, device-reported used percentage/spare and spare threshold, temperature, critical-warning flags, power-on hours, media errors and unsafe shutdowns. Large counters remain exact decimal byte strings when they exceed unsigned 64-bit range. Never invents a health score or NAND-wear attribution.
- Monitoring: monotonic sampling, counter-reset and >5-minute gap protection, hotplug replacement cache invalidation, raw OS read/write rates, separate display-only smoothed write rates (EMA 0.35), process identity (PID plus start token), observed process-tree aggregation, and explicit unknown-first-sample rates.
- Process/service activity: sortable observed write totals for each currently readable process; sum of valid sampled deltas only, not a lifetime counter or a complete session history. Linux recognizes systemd service cgroup membership; Windows SCM PID association is authored but untested. Multiple services sharing a host are shown on one process row, never each assigned the host's I/O. macOS service membership is unavailable. Pause/resume clears rate baselines; manual refresh during a pause reads a snapshot without counting the paused interval.
- Optional Linux service-device accounting reads systemd cgroup v2 `io.stat`, with exact byte totals and interval rates by major:minor device, independent of process I/O. Bounded read-only discovery, service/device identity checks and counter-reset handling; no elevation. Enable the Service-device I/O view under Processes & services or use the probe's `--groups` flag. Nested rows can overlap and must not be summed; unmapped devices can be virtual, and rates are unavailable without stable identities. Snapshot JSON/CSV includes group rows; they are not persisted to history. Fixture-tested; no accessible live cgroup v2 mount in the test environment.
- Windows `ssdhealth_trace` reads existing ETL files or explicitly starts a short memory-only ETW session (1–60 seconds). It retains raw disk/TID rows plus conservative process-lifetime attribution from paired write-init/completion IRPs and observed lifecycle events. Missing/mismatched pairs are unknown; reported loss, out-of-order or malformed lifecycle events suppress process attribution. The portable correlation logic is tested; native Windows collection is uncompiled.
- Linux optional five-second bpftrace diagnostic aggregates issued write requests by major:minor and numeric PID/TID context in bounded in-kernel maps. A separate unprivileged parser reports validated totals, omitted bytes and malformed captures. It does not infer application causality, exact completed bytes, physical media writes or NAND wear. Parser and fixture CLI tested; live eBPF capture unverified because bpftrace is absent here.
- **SQLite schema v2**: WAL, transaction-batched writes, local-only access restrictions on Unix, retention bounds, raw recent write-rate samples with hourly and daily average rollups for configurable 1–30-day retention (default seven days), health readings with source notes, sampled top-process summaries and persisted alerts. Automatic migration of previous `history.tsv` files. Alert debounce history restored on restart.
- Threshold alerts: device SMART failure/critical warning, firmware spare threshold where available, configurable application temperature and spare thresholds, optional high OS disk-write-rate warning. New-alert banners and opt-in desktop notifications respect quiet hours; recording continues. The Qt tray implementation checks message support, aggregates simultaneous alerts (critical preferred), and limits desktop message attempts to one per minute. OS permission/delivery is not guaranteed. Settings and theme are persisted through Qt settings.
- Optional close-to-tray keeps the existing GUI process and collector alive in the logged-in desktop session. The tray menu can restore the window, show alerts, pause/resume and quit. If the tray becomes unavailable, a hidden window is restored. Both desktop notifications and close-to-tray default to off; no system daemon or automatic startup is installed. A native file lock prevents a second collector from opening the same history directory; the OS releases it on exit.
- Six QML pages: Overview, Drives/Details, Processes/Services, History, Alerts and Settings; asynchronous C++ collector, filtering and sorting, dark/light theme, JSON/CSV exports with masked serials and CSV formula-injection mitigation. **GUI not launch-tested.**
- CLI `--diagnose` (standalone read-only capability report without opening the history database), plus independent non-Qt `ssdhealth_probe` target (`--json` / `--once`) for runtime hardware/process inspection even if the QML GUI fails. Foreground `--watch` optionally runs for a fixed number of samples or until Ctrl+C, flushing its local history on graceful stop. CI source workflow, C++ unit tests and live Linux smoke test.

## Build with Xmake (Qt 6.9.1)

Xmake uses the `qt6quick 6.9.1` baseline from the supplied working project, with explicit `Q_OBJECT` MOC inputs, the QtWidgets module for native tray integration, a `QApplication` and Qt `.qrc` QML loading. SQLite is pinned to the Xmake recipe `sqlite3 3.53.0+400` and linked to the static core and downstream targets. The recipe has been identified in the Xmake repository, but dependency resolution **has not been run** here. The `package.requires_lock` policy remains enabled; an actual generated `xmake-requires.lock` requires an Xmake installation.

### Windows 11 Intel/AMD x64 (PowerShell, one command per line)

```powershell
xmake f -p windows -a x64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe
xmake run SSDHealth --diagnose
xmake run SSDHealth
```

The commands above must be run inside the **`SSDHealth` source folder**. On Windows, you can also run the included PowerShell helper:

```powershell
.\scripts\build_windows.ps1 -Probe -Diagnose -Run
```

This helper configures Windows x64, builds, runs tests and then optionally runs the console probe, diagnostics and GUI. Pass `-Configuration debug` for a Debug build; omit `-Run` if you only want checks. `ssdhealth_probe` prints two samples by default (to calculate rates), and accepts `--json` and `--once`.


### Capability diagnostics and complete process export

These commands use the standalone CLI; diagnostics do **not** create or open the history database:

```powershell
xmake run ssdhealth_probe --diagnose
xmake run ssdhealth_probe --diagnose --json
xmake run ssdhealth_probe --once --json --process-limit 0
```

`--process-limit` defaults to 10, accepts 0 for all discovered processes, or a positive cap up to 100000. JSON includes `processesTotal` and `processesIncluded` so truncation is visible. `--diagnose` reports local OS/architecture, privilege state, helper presence and supported/limited capability hints without exposing helper paths or serial numbers. Installed helpers do not guarantee device access.

### Windows disk-transfer tracing

```powershell
xmake build ssdhealth_trace
xmake run ssdhealth_trace --help
xmake run ssdhealth_trace --etl "C:\path\to\disk-io.etl"
```

Supply a kernel disk I/O ETL containing classic DiskIo write events. For process correlation it must also contain write-init, process and thread lifecycle records; traces without these produce unknown rows. The offline reader does not start/stop sessions or require administrative access beyond reading the supplied file.

To capture live on Windows, build first in a normal user shell, then run **only the diagnostic executable** from a separate elevated PowerShell if ETW requires it:

```powershell
.\build\windows\x64\release\ssdhealth_trace.exe --live 5
```

The capture uses a uniquely named real-time session with no ETL output, a 1–60-second duration, a bounded tracking map and Ctrl+C cleanup. It never takes over an existing session. If cleanup reports a failure, inspect the exact session name in the error using `logman query -ets`. Forced termination or OS crashes may leave an owned ETW session running; inspect and stop only the named SSDHealth session if necessary. Do not run the GUI or Xmake as administrator just to trace. Disk/PID/TID values apply only to the capture; the lifetime token is an observation ID, not a system process start-time. Issuing context is not original application responsibility (writeback/shared kernel workers), and bytes are not NAND writes. Native SDK build, cleanup, loss reporting and live event decoding require Windows testing.

### Linux block-request tracing

Optional bpftrace (0.22+), compatible tracepoint fields and kernel privileges are required. Verify that `dev`, `bytes` and `rwbs` are present:

```bash
sudo bpftrace -lv 'tracepoint:block:block_rq_issue'
bash scripts/test_trace_linux.sh
set -o pipefail
sudo bpftrace -q scripts/block_write_trace.bt | ./build/trace-check/ssdhealth_trace --block-report
```

Only bpftrace is elevated. The script requests a five-second capture, with a 4096-key map and no per-event output or file path collection. The report parser validates start/end markers and aggregate totals; a missing-map byte count is calculated from the independent total, not a claim of complete kernel coverage. An empty complete capture is valid. Nonzero bpftrace exit, malformed output or partial maps require investigation. Numeric IDs may be reused, and layered devices and retries may count the same logical write more than once. No GUI/background capture is started. The script is source-only until a compatible host is tested.

### Linux service-device I/O

```bash
xmake run ssdhealth_probe --groups
xmake run ssdhealth_probe --groups --json
bash scripts/test_group_io_linux.sh
```

Two snapshots are needed for a rate; `--once` returns counters only. `--groups` is snapshot-only and cannot be combined with `--watch`. The GUI option defaults to off. Cgroup visibility, the I/O controller and systemd service units determine availability; non-systemd workloads and hidden services may be excluded.

### Continuous foreground collector (all platforms)

```bash
xmake run ssdhealth_probe --watch --interval 4
xmake run ssdhealth_probe --watch --interval 2 --samples 5
```

Press Ctrl+C to stop an indefinite watch. `--watch` uses the CLI's normal per-user data directory and built-in alert/retention defaults (not GUI preferences). It prints startup and newly raised alerts, not high-volume continuous snapshots. Set `SSDHEALTH_DATA_DIR` to a dedicated user-owned directory to deliberately share a history location between CLI and GUI; stop one before starting the other. Their default directories may differ. Neither creates a startup task/service. Desktop quiet hours apply to GUI notifications, not terminal output. The watch path is implemented and builds on Linux with SQLite; unattended collection and OS startup services remain unverified.

### Linux x86_64

```bash
xmake f -p linux -a x86_64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe
xmake run SSDHealth --diagnose
xmake run SSDHealth
```

### macOS Apple Silicon ARM64

```bash
xmake f -p macosx -a arm64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe
xmake run SSDHealth --diagnose
xmake run SSDHealth
```

These Xmake GUI commands have **not** been executed or verified in this environment; real Xmake/Qt builds and runtime QML deployment are required on target machines. Runtime Smartmontools installation is optional and independent from Xmake.

### Verified Linux core-only smoke test (no Qt/Xmake)

```bash
./scripts/test_core_linux.sh
```

Requires a C++20 compiler and SQLite development headers/library (e.g. `libsqlite3-dev`). The previous 0.3.0 release passed 155 unit checks; the 0.7.0 full regression build remains blocked in the current environment by missing `sqlite3.h`. Independent process activity, desktop policies and group/trace aggregation can run without SQLite, Qt or Xmake:

```bash
bash scripts/test_activity_linux.sh
bash scripts/test_desktop_linux.sh
bash scripts/test_group_io_linux.sh
bash scripts/test_trace_linux.sh
```

The four commands passed 22, 47, 39 and 31 checks respectively (139 total), with GCC 14 on Debian 13. See the verification report for the exact scope.

## Safety, privacy and data meanings

- Never performs destructive tests, firmware operations, raw disk writes or process termination. It performs read-only health queries and ordinary process/disk counters.
- Ordinary viewing does not proactively request administrator/root elevation. Restricted health metrics display their permission/unavailable states; no helper or whole-app elevation is installed.
- **Per-process I/O ≠ physical-disk I/O ≠ SSD firmware host writes ≠ NAND flash wear.** In particular, Windows process I/O counters can include non-disk I/O; none reliably attributes a process to NAND wear or a specific physical SSD.
- Missing/stale readings are unknown, not zero or healthy. No synthetic health score.
- The app stores historical data locally in `AppLocalDataLocation` in `history.sqlite3` (with `-wal`/`-shm` while running); configurations use Qt `QSettings`. Database permissions are user-only on Unix. Snapshot exports mask serials but may include process paths; review them before sharing.
- The project does not install a background daemon or transmit telemetry over a network. History exists only for periods when the GUI process (including its opt-in tray mode) or foreground watch is running. A competing collector receives an explicit history-lock error; do not delete `collector.lock` while an instance is running.
- The prior TSV history file is migrated to SQLite on the first run; the previous file is renamed `history.tsv.migrated` after successful import.

## Release scope / next gates

- **Not yet verified:** Qt/QML launch/build with Xmake, Windows/macOS native compilation, actual SSD hardware-health readings on any system, clean-machine deployment and packaging.
- **Not yet complete:** APFS and Windows dynamic/Storage Spaces topology, SATA/USB native SMART, native ETW/eBPF capture verification and GUI trace integration, exact per-device per-process/per-service causality, native Windows service mapping validation, macOS service attribution, automatic scoped elevation helpers, desktop notification delivery verification, persistent login/boot service, broader hard-case tests, full accessibility review, runtime packaging/signing/notarization. Tray/background and notification GUI paths are authored but QML-unverified.
- Own project license is still **undecided** in `LICENSE`; Qt and SQLite license/notice obligations are recorded in `THIRD_PARTY_NOTICES.md`.

Full retained per-phase implementation checklist: [TODO.md](TODO.md). Source architecture: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Platform matrix: [docs/PLATFORM_SUPPORT.md](docs/PLATFORM_SUPPORT.md).


## v0.8.0 local builds and staging

Windows 11 x64 PowerShell, from the extracted `SSDHealth` folder (one command per line):

```powershell
xmake f -p windows -a x64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe --json
xmake run SSDHealth
```

After building, locate the actual `SSDHealth.exe` and `windeployqt.exe` from the **same Qt 6.9.1 SDK** and stage runtime dependencies:

```powershell
.\scripts\package_windows.ps1 -Executable 'PATH_TO_SSDHealth.exe' -WinDeployQt 'PATH_TO_windeployqt.exe'
```

`windeployqt` may not be included in a minimal Xmake Qt package. If missing, install the matching Qt deployment tools; do not mix Qt SDK versions. Staging is not an installer and requires a clean-machine test.

macOS ARM64:

```bash
xmake f -p macosx -a arm64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run SSDHealth
./scripts/package_macos.sh /path/to/SSDHealth.app /path/to/macdeployqt
```

Linux x86_64:

```bash
xmake f -p linux -a x86_64 -m release -y
xmake -y
xmake run ssdhealth_tests
xmake run ssdhealth_probe --json
xmake run SSDHealth
./scripts/package_linux_cli.sh "$(pwd)/build/core-check/ssdhealth_probe"
```

The last Linux packaging command assumes the independently compiled fallback probe exists from `bash scripts/test_core_linux.sh`. The Linux archive contains only the CLI, **not** the Qt GUI. macOS signing/notarization and Windows installer creation remain outstanding.
