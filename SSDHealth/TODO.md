## v0.10.0 increment
- [x] GUI `--diagnose` uses the standalone non-mutating capability provider instead of constructing a Monitor.
- [x] GUI `--diagnose --json` and text diagnostics options have explicit validation.
- [ ] Verify GUI diagnostic execution on actual Qt/Xmake Windows x64 build.
- [ ] Verify Windows/macOS native compilation, hardware SMART and deployment.

## v0.9.0 continuation (2026-11-15)

- [x] Add CLI-only local capability diagnostics without creating SQLite history files; Linux runtime-tested.
- [x] Add explicit process-export total/included counts and configurable process cap; Linux runtime-tested.
- [x] Add diagnostics/JSON unit and CLI integration tests; Linux core 296/296 passed.
- [!] Windows/macOS diagnostics paths authored but not compiled or runtime-tested.
- [ ] Qt/Xmake GUI build and real SSD SMART validation on target hardware remain open.

# SSDHealth — persistent phase checklist

Checked means **implemented and verified in the environment**; `[!]` means **partially implemented, authored but not compiled, or runtime-unverified**; `[ ]` means **not implemented**. Do not infer full phase completion from an individual check mark.

Historical status (v0.7.0): **139 independent checks passed, 0 failed** (31 trace, 39 group/trace, 47 desktop/collector, 22 process activity). Prior version 0.3.0 passed 155 full core checks. Current full build remains blocked by absent SQLite headers, and Qt/Xmake are unavailable. Added optional Windows real-time ETW with lifetime correlation and Linux bpftrace aggregation; native capture and GUI remain unverified. See `docs/VERIFICATION.md`.

## ORDERED IMPLEMENTATION TODO — execute in sequence and track completion

### Phase 0 — Repo, platform inventory, constraints
- [x] Create a real repo with `src/core`, `src/platform/{windows,linux,macos}`, `src/app`, `src/qml/{components,pages}`, `tests/{unit,integration,fixtures}`, `assets`, `docs`, and `scripts`.
- [x] Add `README.md`, `LICENSE` placeholder with an explicit decision needed if applicable, `.gitignore`, `CHANGELOG.md`, `THIRD_PARTY_NOTICES.md`, `docs/ARCHITECTURE.md`, `docs/PLATFORM_SUPPORT.md`, and a persistent `TODO.md` containing every phase and acceptance criterion.
- [!] Identify at runtime OS/architecture, administrative privileges, available helper binaries, supported API versions, and whether devices are physical, virtual, USB-attached, or behind RAID/bridges.
- [x] Document minimum supported OS versions and explicitly record any hardware features that require real-device testing.
- **Gate:** project is coherent and buildable before feature expansion; no empty success-path mocks disguised as backends.

**Actual status:** Repository and docs created; runtime environment detection lacks robust OS API-version/privilege/bridge classification.


### Phase 1 — Get the exact working Xmake + Qt skeleton building FIRST
- [!] Implement `xmake.lua` using the above Qt 6.9.1 pattern, static `SSDHealthCore`, Qt `SSDHealth` application, and runnable test target(s).
- [!] Add minimal `main.cpp`, QML `ApplicationWindow`, `qml.qrc`, a C++ QObject controller and explicitly MOC-processed headers; verify resource loading.
- [!] Make Debug/Release configurations and conditional native syslinks work. Prefer Qt abstractions for shared code, native libraries only behind OS-specific targets.
- [ ] Execute actual build/run commands in available environments and fix all C++/QML/Xmake errors before proceeding.
- **Gate:** UI launches and a smoke test runs; provide command outputs, never merely say 'should compile'.

**Actual status:** Xmake and QML skeleton authored but no Xmake/Qt present to build or launch. The phase gate remains OPEN.


### Phase 2 — Core types and capability architecture
- [x] Define `DriveId`, `PhysicalDrive`, `LogicalVolume`, `DriveMetric<T>`, `HealthSnapshot`, `ProcessId` (PID + start time), `ProcessIoSnapshot`, `WriteActivitySample`, and `CapabilityStatus` with source/time/support/permission/error metadata.
- [x] Define interfaces `IDriveEnumerator`, `IHealthProvider`, `IProcessIoProvider`, `IPhysicalDiskIoProvider`, `IStorageTopologyProvider`, `IHistoryStore`, `IAlertEngine`.
- [!] Introduce robust numeric/unit handling: bytes vs sectors vs NVMe 512,000-byte data units, base-10 GB/TB vs GiB/TiB, overflow-safe parsing of large/128-bit counters, missing fields, wrap/reset detection.
- [!] Make provider selection deterministic with discovery, support state, priority/fallback, and tests for selection logic; no assumptions that one provider handles all SSDs.
- **Gate:** mocked providers work end-to-end through the core without dependencies on QML.

**Actual status:** Data types and interfaces exist and core compiles; provider-selection priority/fallback, NVMe 128-bit counters, raw/smoothed rate calculations and large-unit conversion are fixture-tested; provider fallback and native integration still require real-device tests.


### Phase 3 — Enumerate and map ALL relevant drives
- [!] Windows: enumerate physical disks, disk/volume association, bus type, model, serial, storage properties; handle Storage Spaces, dynamic disks, RAID and removable USB/Thunderbolt where exposed.
- [!] Linux: enumerate via `/sys/block`, udev/UDisks2 or other verified facilities; handle nvme, SATA, dm-crypt, LVM, mdraid, partitions and mountpoints.
- [!] macOS ARM64: use Disk Arbitration / IOKit and relevant stable APIs to enumerate physical media, APFS containers and volume-to-device relationships; don't assume unrestricted internal SMART.
- [!] De-duplicate physical devices across discovery sources and handle device insertion/removal, suspend/resume and device identifier changes.
- [!] Display virtual disks as virtual, with unavailable physical health information rather than fake numbers.
- **Gate:** accurate device/volume inventory and topology tests using fixtures, with platform-specific smoke checks when accessible.

**Actual status:** Linux real sysfs/procfs enumeration runtime-probed; sysfs device-mapper/LVM/md/partition ancestry, major:minor mount mapping and USB/SATA/virtio transport classification fixture-tested. Windows and macOS backends authored but uncompiled; APFS and complex Windows storage topology remain incomplete.


### Phase 4 — Real SMART, NVMe and hardware health
- [!] Integrate `smartctl`/smartmontools where present, preferring its JSON output and handling its non-zero exit **bitmask** correctly (non-zero does not always mean no useful data). Never interpolate device identifiers into shell commands.
- [!] Provide robust native fallbacks: Windows documented storage/NVMe interfaces and available reliability counters; Linux sysfs/ioctl/libnvme if useful; macOS IOKit/DiskArbitration only for supported fields.
- [!] Detect USB bridge/RAID support limits; don't automatically run risky vendor-specific probes or destructive tests.
- [!] Normalize NVMe health/wear/temperature/host-write counters, SATA SMART differences and vendor-specific raw fields with explicit units and sources. Allow multiple temperature sensors where supplied.
- [ ] Add model/vendor firmware nuance only when backed by documented rules; no universally fabricated remaining-life percentage.
- [!] Record SMART status, attribute source and freshness; show correct degraded health and unknown states.
- **Gate:** parse real or authentic fixture outputs for NVMe, SATA, USB-limited, SMART-disabled and partial Apple Silicon cases.

**Actual status:** Optional smartctl JSON with direct argv, timeout and exit-bitmask tolerance; native read-only NVMe SMART/Health log queries authored for Linux and Windows, with 128-bit log parsing fixture-tested on Linux. Synthetic disabled/USB bridge/Apple-like partial responses and empty NVMe logs are also fixture-tested, with clear unavailable states. Neither real SSD access nor Windows native code compiled/hardware-tested; SATA/USB native fallback remains absent.


### Phase 5 — Physical disk activity and sampling
- [!] Obtain per-physical-drive read/write byte deltas and rates via OS facilities (e.g. Windows performance/storage counters, Linux `/sys/block/*/stat`, macOS available disk I/O statistics); account for sectors, units, counter reset and topology.
- [!] Implement asynchronous sampling with configurable refresh interval, rate smoothing, paused/background mode and immediate refresh without UI blocking.
- [!] Correctly handle first sample, counter wrap, sleep/hibernation, drive removal and zero/negative elapsed time.
- [!] Persist enough information to explain the difference between "host writes" and "NAND wear".
- **Gate:** reproducible metric-unit and sampling tests, including reset/suspend fixtures.

**Actual status:** Linux disk counters previously live-probed; Windows IOCTL and best-effort macOS IOKit disk-driver counters authored but not compiled/tested. First-sample/delta/reset, raw read/write rates, display-only EMA smoothing, long-gap rejection and changed-device invalidation unit-tested in prior release. Pause/resume UI and monitor baseline reset authored, with core process reset tests passed; GUI is unverified. Full suspend/hotplug integration remains absent.


### Phase 6 — Per-process and service disk write monitoring
- [!] Windows: enumerate real processes and obtain process I/O counters using supported APIs (`GetProcessIoCounters` etc.); handle protected/inaccessible processes, PID reuse, short-lived processes and Windows services mapped to host processes.
- [!] Linux: parse `/proc/<pid>/io` and process metadata safely, respecting hidepid/permission restrictions; distinguish `wchar` from `write_bytes`, and track short-lived processes where event tracing is feasible.
- [!] macOS ARM64: use `libproc`/`proc_pid_rusage` where accessible, with explicit access-limited fallbacks; avoid depending on special Apple entitlements without permission to distribute them.
- [!] Compute write-rate deltas and sorting, top processes, process trees and time-window totals; attribute unreadable/unobserved writes to an Unknown/System category rather than silently dropping them.
- [!] Add an **optional**, capability-gated deeper tracer: ETW on Windows, eBPF/tracepoints on Linux where permission/kernel support allows, supported macOS telemetry where legally/technically available. If exact per-device per-process attribution is not implementable, clearly present logical I/O totals instead of pretending.
- **Gate:** actual top-writer list on supported OS; unit tests for PID reuse, disappearing processes and permission failures.

**Actual status:** Linux process counters live-probed; PID reuse/deltas, first-sample and observed-write cumulative tracking tested. Linux systemd cgroup membership and optional v2 service-device accounting fixture-tested; live environment had no accessible cgroup v2 mount. Windows standalone offline/live ETW source now tracks IRP pairs and observed process/thread lifetimes, with unknown attribution and loss suppression, and portable fixtures passed. Linux bounded bpftrace script and standalone report parser authored; parser and CLI fixture tested, kernel capture unverified. Windows SCM mapping and ETW native code uncompiled. macOS membership unavailable. Verified actual issuing-context capture, GUI integration, cross-device original application causality and reliable unattributed write measurement remain open.


### Phase 7 — History, retention and SSD-friendly behavior
- [!] Use SQLite or another robust local persistence engine verified through Xmake; schema migrations, WAL policy as appropriate, batched writes and bounded retention.
- [!] Persist drive-health snapshots, physical I/O samples, selected process summaries, alerts, app settings and source/quality metadata.
- [!] Implement bounded data size, downsampling/hourly/daily aggregates and retention preferences to prevent the monitor itself from becoming a high-write process.
- [!] History graphs must handle missing points and disconnected drives; include clear time windows and units.
- [!] Separate "monitored while the app is running" from "persistent background monitoring"; implement an optional lightweight background collector only if its OS-specific installation/permissions and lifecycle are fully handled.
- **Gate:** data survives restart, migration works, history stays bounded, and test writes are measured/limited.

**Actual status:** SQLite v2 WAL history, schema migration from v1, import of legacy TSV, raw/hourly/daily rollups, bounded age/row retention, sampled health/process/alert records and alert debounce restore implemented. Configurable 1–30-day retention core-tested. Added native exclusive per-directory collector lock with real Linux contention/crash-release tests. Optional GUI close-to-tray and foreground watch with graceful stop are authored, not runtime-verified. No auto-start service/daemon, unattended session persistence or measured production SSD-write budget.


### Phase 8 — Alerts and sensible health interpretation
- [!] Implement threshold-based alerts for available-spare warnings, critical SMART events, elevated temperature, media errors and unexpected write rates; use hardware warnings as primary signals.
- [!] Debounce and silence repeated alerts; include quiet hours, notification permission detection, threshold configuration and per-drive alert history.
- [!] Identify likely write-heavy processes over a chosen time interval, but never claim causation for NAND wear without evidence.
- **Gate:** tests for threshold crossing, alert spam prevention, missing metrics and stale readings.

**Actual status:** SMART warning, temperature/spare/media/write-rate thresholds and 30-minute debounce tested previously. New alert-only presentation, critical-first grouping, quiet hours and desktop throttling core-tested. Opt-in Qt tray messages with API capability detection and persisted preferences authored; real OS notification permission/delivery and QML are unverified. Muting never suppresses recording.


### Phase 9 — Complete Qt/QML application, not a skeleton
- [!] Build polished Overview, Drives, Drive Details, Processes/Services, History, Alerts and Settings pages plus loading/empty/error/no-permission/unsupported states.
- [!] Implement reusable QML sidebar, navigation, toolbar, search, sortable/filterable tables, progress indicators, accessible icons, dialogs, notifications, and context help.
- [!] Display actual data from asynchronous C++ list models (`QAbstractListModel`/suitable models) with updates and stable identity; no fake figures in production paths.
- [!] Provide drive status, recent trends, health attributes with provenance, top writers by rate and total, time-window controls and optional export (CSV/JSON with privacy sanitization).
- [!] Make window resizing, high-DPI scaling, keyboard navigation, screen-reader labels and dark/light themes usable on Windows/macOS/Linux.
- **Gate:** all views navigable and wired to real core/provider data; no dead buttons.

**Actual status:** Six QML sections and drive details authored with sorting/filtering, updated retention and quiet-hour settings, new alert banner, masked JSON/CSV export, service-name search, service-only filter, observed write totals and pause/resume. Entire GUI uncompiled/unlaunched because Qt6 absent. QML navigation, keyboard accessibility and deployment remain to be runtime-checked.


### Phase 10 — Permissions, security, privacy and hard cases
- [!] Scope elevation to the smallest necessary helper operation, explain why elevation is needed, and never launch the whole GUI as root by default.
- [!] Treat subprocess outputs/JSON/device metadata as untrusted, impose timeouts/output limits and executable path checks; avoid shell execution of untrusted strings.
- [!] Keep local-only by default, no telemetry sent anywhere; mask sensitive serial numbers in ordinary displays/logs/exports.
- [!] Make unsupported Apple Silicon SSD wear telemetry an explicit capability limitation; handle smartctl absent, sandboxing, device disappear/reappear and inaccessible processes gracefully.
- [!] Handle multiple simultaneous users/sessions, VM devices, NVMe namespaces and USB SMART bridge quirks as supported or explicitly limited.
- **Gate:** permission-denied and malicious/invalid fixture tests cannot crash the app; errors are actionable.

**Actual status:** Read-only storage queries, local, serial masking, no shell use in app, timeouts, bounded JSON, Unix user-private SQLite database permissions, and CSV formula-injection mitigation. Explicit trace-only commands permit separately elevated Windows CLI or Linux bpftrace process, never elevated GUI by default. No automatic elevation helper, OS sandbox compatibility review, or comprehensive privilege/hardening validation.


### Phase 11 — Unit, integration and hardware validation
- [!] Unit tests for parsers, unit conversions, large counters, device identity, provider fallback, topology, sampling, alert rules, persistence and process identity.
- [!] Integration fixtures for Windows/Linux/macOS device inventories; real or sanitized smartctl JSON fixtures from different devices.
- [!] Native smoke tests per OS for discovery, permissions, process I/O, SMART partial support, drive plug/unplug and sleep/resume where test hardware is available.
- [!] Include a diagnostic `--diagnose` or diagnostics export to report provider capability/errors without exposing secrets.
- [!] Add CI matrix Windows x64, Linux x86_64, macOS ARM64 (native runner if possible); verify build/test, and explicitly state when hardware tests cannot run in CI.
- **Gate:** tests pass on accessible environments, failing platforms are reported honestly with exact build errors.

**Actual status:** Previous 0.3.0: 155 assertions, GCC/Clang and sanitizers passed; live CLI and disk probe executed. Current 0.7.0: 139 independent checks passed, including 31 new trace assertions and Linux reader fixture execution. Full regression blocked by missing `sqlite3.h`. Native SSD hardware matrix, ETW/bpftrace execution, Qt/QML runtime, Xmake CI execution and deployment verification remain outstanding.


### Phase 12 — Packaging, licensing, reproducibility, final deliverables
- [!] Package the app with Qt runtime/QML plugins and platform libraries, without hard-coded developer machine paths; verify clean-machine/clean-user startup.
- [!] Windows x64 distribution, macOS ARM64 `.app` plus signing/notarization instructions, Linux x86_64 distribution with known system-library dependencies and installation instructions. Don't falsely claim signing if credentials unavailable.
- [!] If using `smartctl` as a bundled tool, respect its GPL license and provide license/source obligations; alternatively discover a legitimate user-installed `smartctl` executable and give instructions. Keep optional-tool detection operational.
- [!] Pin/lock Xmake packages, include clean rebuild commands, provider capability matrix, limitations, test evidence and a complete source ZIP.
- [!] Update `TODO.md` with `[x]` **only for implemented and checked work**; report `[ ]` or `[!]` plus reason where unverified. Do not declare Windows/macOS/Linux working solely from compilation on one OS.
- **Final gate:** a user can launch the app, see real discovered SSDs, view supported health metrics, identify top logical disk writers, inspect history, and understand unsupported metrics **without encountering placeholders or invented data**.

**Actual status:** README, v0.7.0 source release, build scripts, third-party notices and CI config authored; Xmake lockfile can only be generated when dependencies resolve. No Qt runtime bundling, native executables, notarization or clean-machine verified package.




## v0.8.0 continuation (2026-11-15)

- [x] Harden external helper path/timeout/output-limit handling and test on Linux.
- [x] Add Windows Qt runtime staging script (script authored; native deployment **unverified**).
- [x] Add macOS Qt runtime staging script (script authored; native deployment **unverified**).
- [x] Stage and inspect Linux x86_64 diagnostic CLI archive locally; no GUI included.
- [x] Run Linux core suite (282 checks, zero failures) and four independent regression scripts.
- [ ] Build/launch Qt GUI on Windows, Linux and macOS; verify actual windeployqt/macdeployqt behavior.
- [ ] Sign/notarize packages and validate clean-machine launch.
- [ ] Verify real SSD SMART and advanced tracing on native hardware.
