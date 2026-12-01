## 0.10.0 (2026-11-15)
- Unify GUI and CLI capability diagnostics without opening history or creating a monitor.
- Add explicit GUI command-line argument validation and human-readable/JSON modes.
- Add source contract regression checks for diagnostics and Windows launch commands.
- Recheck Linux core and standalone regression suites; Qt GUI/native platforms still unverified.

# 0.9.0 — 2026-11-15

- Added non-invasive standalone `ssdhealth_probe --diagnose [--json]` reporting OS/architecture, effective privileges, available helpers and relevant capabilities without creating history data.
- Added `--process-limit N` to snapshot exports (0 = all, default = 10) and explicit `processesTotal`/`processesIncluded` JSON fields to prevent silent truncation.
- Added unit and Linux CLI integration tests for capability reporting, JSON validity, no history side effects, and export limits.
- Full Linux core: 296 assertions passed. Windows/macOS/Qt not compiled or hardware-tested.

## 0.8.0 — Subprocess safety and distribution staging

- Require absolute paths and valid timeout/output limits for external helper execution.
- Isolate POSIX helper subprocesses in a process group and stop inherited-pipe descendants on timeout/output-limit failure.
- Add regression checks for helper path validation, output caps, and timeouts.
- Add explicit Qt runtime staging scripts for Windows/macOS and a Linux CLI-only tarball script.
- Re-run Linux core and independent regression suites. No native Qt/Xmake or Windows/macOS runtime verification claimed.

# Changelog

## 0.7.0 — optional live I/O tracing (2026-11-15)
- Windows real-time ETW diagnostic (1–60 seconds, memory-only, uniquely owned session with Ctrl+C cleanup), alongside existing offline ETL mode.
- Added conservative write-init/complete IRP and process/thread lifecycle correlation, capture-local lifetime IDs, unknown attribution and suppression on reported loss, invalid timeline or tracking limits.
- Linux optional bpftrace five-second block-request write aggregation, separate bounded CLI parser, missing-map-byte reporting and no automatic elevation.
- Added 31 trace assertions and exercised the Linux reader against a fixture; all 139 independent checks passed. Native ETW capture and bpftrace execution remain unverified.

## 0.6.0 — service-device accounting and offline tracing (2026-11-15)
- Added opt-in Linux systemd cgroup v2 block-device I/O snapshots, bounded scans, exact totals and identity-aware rates; explicit partial/missing states and hierarchical-overlap warning.
- Wired new QML view, snapshot probe `--groups`, and JSON/CSV exports. Group samples are not persisted.
- Added Windows-only offline classic DiskIo ETL reader and tested bounded portable transfer aggregation; no automatic capture or inferred PID/service causality.
- 39 new group/trace checks, 22 process checks and 47 desktop checks passed; current monitor and probe translation units compiled. Live cgroup accounting unavailable, Windows ETL reader and GUI uncompiled.

## 0.5.0 — desktop alerts and collector lifecycle (2026-11-15)
- Added optional Qt desktop tray integration, close-to-tray, restore, alert navigation, pause/resume and explicit quit. Unavailable trays fall back to normal close; a hidden window is restored if the tray disappears. Both opt-ins persist and default to off.
- Added new-alert-only notification presentation, critical-first aggregation, quiet-hour suppression and 60-second desktop rate limiting. Old stored alerts are not replayed; records still persist when muted.
- Added foreground `ssdhealth_probe --watch --interval N [--samples N]`, validated options, graceful Ctrl+C/SIGTERM stop and final history flush. No boot service installed.
- Added native exclusive history-directory collector lock, cross-process contention test and crash-release behavior. GUI and CLI accept a dedicated `SSDHEALTH_DATA_DIR` override. GUI shutdown waits for its own sampling worker and handles flush errors.
- 47 desktop/collector checks and 22 process-activity checks passed on Linux; changed monitor/CLI translation units compiled. Full SQLite-dependent build, Qt tray behavior and Windows/macOS native paths are not verified in this environment.

## 0.4.0 — process activity and service association (2026-11-15)
- Added observed per-process write totals using only valid sampled PID/start-token deltas; counter resets, long gaps, PID reuse, inaccessible processes and pause gaps do not manufacture writes.
- Added Linux systemd cgroup membership parsing for service units, excluding scope units and user-manager wrappers. Windows service-to-PID association via read-only SCM enumeration authored, not compiled.
- Process table supports service-name filtering, services-only display and observed-write sorting; JSON/CSV and standalone CLI include service provenance and observed write totals. No 300-process truncation before UI filtering.
- Added pause/resume and manual-refresh baseline resets. No OS service or persistent background collection is implied.
- Independent process activity suite: 22 checks passed, including live Linux process sampling. Full SQLite-dependent regression build blocked by missing `sqlite3.h`; monitor and CLI translation units compiled independently. Qt/Windows/macOS remain unverified.

## 0.3.0 — third development batch (2026-11-15)
- Added self-contained `ssdhealth_probe` console target without Qt/QML. Serial-masked JSON or text output can inspect real drive and process providers; two samples yield interval rates.
- Added configurable SQLite history retention (1–30 days); kept hour/day rollups and hard row limits.
- Added display-only smoothed OS write rates with independent raw write/read rate metrics; rate alerts and stored history remain un-smoothed.
- Added core-tested quiet-hour policy (supports midnight wrap) and in-app new-alert banner controls. Quiet hours never silence alert evaluation or storage; system notifications remain outstanding.
- Added best-effort Linux transport classification for SATA, USB bridges and virtual/virtio media, with unit tests.
- Added negative SMART fixtures for disabled reports, USB bridge limitations, partial device data, empty NVMe logs and implausible zero temperatures; no simulated data in runtime paths.
- Made Windows PowerShell build/run helper launch diagnostics/probe/GUI optionally. Optimized Linux core smoke script to build shared objects once.
- Portable/Linux suite expanded to 155 passing checks with GCC, Clang and ASan/UBSan. GUI and Windows/macOS code remain runtime unverified.

## 0.2.0 — substantial follow-up implementation (2026-11-15)
- SQLite history v2, migration from previous TSV and repair of incomplete v1 databases, versioned WAL persistence of health readings, process summaries and alert history. Raw/hourly/daily rate rollups and seven-day retention with bounded row counts.
- Native, **read-only** NVMe SMART log queries authored for Linux and Windows; exact 128-bit log counter parser with 512,000-byte data-unit conversions and real firmware spare thresholds. Windows source not compiled and no physical NVMe hardware tested.
- Linux sysfs dm-crypt/LVM/md/partition topology with major:minor mount mapping, backed by fixture tests. Best-effort macOS IOKit block-driver read/write counters authored, not compiled.
- Process missing-baseline state, hotplug cache invalidation, long-sample-gap rejection, configurable alert thresholds with restart-resistant debounce, persisted UI theme and JSON/CSV exports.
- Portable/Linux tests expanded to 112 passing checks; C++ compiled with GCC and Clang and tested under AddressSanitizer/UndefinedBehaviorSanitizer. Live Linux probe still lacks consumer SSD/SMART access.
- Updated architecture, platform matrix, actual verification report, CI and status checklist. GUI/Windows/macOS remain runtime unverified.

## 0.1.0 — initial implementation
- Platform-gated disk/process polling and smartctl JSON integration.
- QML desktop screens, bounded local trend log, alerts, diagnostics and initial tests.
