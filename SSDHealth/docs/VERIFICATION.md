# v0.10.0 verification (2026-11-15)

GUI diagnostic command path is source-reviewed and shares the tested `ssd::collectDiagnostics()` implementation with the standalone CLI. **Qt is unavailable, so GUI executable compilation and launch remain unverified.** See test command outputs in the release response. Windows/macOS compilation and real SSD hardware validation are still pending.

# v0.9.0 verification addendum (2026-11-15)

**Executed in Linux container:** `bash scripts/test_core_linux.sh` compiled the full Linux core and standalone probe with SQLite and passed **296/296** unit checks, followed by a live device/process probe. `bash scripts/test_diagnostics_linux.sh` passed JSON parsing, no history side effects and default/all-process export checks. Independent `test_activity_linux.sh`, `test_desktop_linux.sh`, `test_group_io_linux.sh`, and `test_trace_linux.sh` completed successfully. The diagnostic output reported Linux x86_64, kernel and helper capabilities.

**Not executed:** Qt/Xmake GUI build, Windows/macOS compilation, physical SSD SMART hardware tests, privileged ETW/eBPF capture, native deployment scripts, clean-machine startup, signing or notarization. The diagnostics status is a capability hint, not a hardware-access guarantee.

# v0.8.0 verification addendum (2026-11-15)

**Executed in Linux container:** `bash scripts/test_core_linux.sh` passed 282/282 core checks and ran live block/process probes; independent activity, desktop, group-I/O and trace scripts returned exit code 0. `scripts/package_linux_cli.sh` produced a tar.gz and its file listing was checked. Linux CLI binary was built with a system SQLite development library.

**Not executed:** Xmake, Qt GUI, Windows/macOS native code, Qt deployment tools, actual consumer SSD SMART tests, live ETW/eBPF capture, installer clean-machine launch, code signing/notarization. Package scripts on Windows/macOS are staging recipes, not verified release packages.

# SSDHealth 0.7.0 — verification report (15 November 2026)

This report strictly distinguishes authored code, compiled code, runtime probes and physical-device verification. **The GUI and Windows/macOS backends were not compiled in this environment.** There is still no verified production desktop release.

## Current release: 0.7.0

GCC 14, Linux x86_64:

```text
bash scripts/test_trace_linux.sh
Trace checks: 31 passed, 0 failed
Total bytes: 12288; bytes not present in map: 0
bash scripts/test_group_io_linux.sh
39 passed, 0 failed
bash scripts/test_activity_linux.sh
Process activity checks: 22 passed, 0 failed
bash scripts/test_desktop_linux.sh
Desktop policy and collector checks: 47 passed, 0 failed
```

The new portable tests cover process/thread ID reuse, pending I/O across process exit, duplicate IRPs, read/flush retirement, missing init, mismatched TID, stale request timeout, timestamp ordering, missing lifetimes, capacity and integer saturation, Linux map parsing, overflow, duplicates, malformed device numbers and truncation. The 31 tests also passed GCC AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. Linux fixture CLI executed without Qt or SQLite. No bpftrace installed, no Windows SDK/compiler, no Qt or Xmake; no native trace execution is claimed. Full SQLite-dependent test suite remains blocked by missing `sqlite3.h`.

Windows acceptance: run offline mode on an ETL containing full lifecycle and disk init/completion events, compare raw disk transfer totals to WPA, verify unknown rows and ID reuse, and verify that a known lost-event trace withholds the correlated summary. In a separate trace-only elevated console, run `ssdhealth_trace.exe --live 5`, inspect the owned session before/after normal stop and Ctrl+C, and check ETW loss counters and access-denied handling. Use only ordinary workloads. Linux acceptance: inspect tracepoint format, execute the bpftrace pipeline on a compatible kernel and compare issuing-device observations to other kernel telemetry; never assume exact process causality. Both native acceptance gates are open.

## Historical release: 0.6.0

GCC 14 C++20, Debian 13 Linux x86_64:

```text
bash scripts/test_group_io_linux.sh
Live capability: No accessible cgroup v2 mount; service-device accounting unavailable
39 passed, 0 failed
bash scripts/test_activity_linux.sh
Process activity checks: 22 passed, 0 failed
bash scripts/test_desktop_linux.sh
Desktop policy and collector checks: 47 passed, 0 failed
```

The 39 new checks cover parsing exact 64-bit counters, malformed/duplicate records, hierarchy, identity changes, resets and gaps, missing mappings, simulated filesystem discovery, CLI options, unsupported live cgroup state and bounded/saturating disk-transfer summary. The monitor and probe translation units compiled with GCC warnings enabled. Windows ETL ingestion and QML are source-only. No actual ETL or cgroup-device event capture was verified. Full build still blocked by missing SQLite headers and no Xmake/Qt.

On Windows, build and run `ssdhealth_trace` with an existing known disk-I/O ETL and compare event counts/bytes to WPA. Confirm unknown issuing thread IDs, missing fields, zero matching events, and malformed captures have explicit results. On Linux, compare `--groups --json` to visible `io.stat` counters on a systemd cgroup v2 host. Confirm toggling/pausing, service restarts and missing device mappings do not produce false rates.

## Historical release: 0.5.0

Executed on Debian GNU/Linux 13 x86_64 with GCC 14:

```bash
bash scripts/test_desktop_linux.sh
# Desktop policy and collector checks: 47 passed, 0 failed
bash scripts/test_activity_linux.sh
# Live readable=3, rated=3, service-labelled=0, denied=0
# Process activity checks: 22 passed, 0 failed
```

The desktop suite checks capability gates, disabled defaults, quiet hours, critical-first aggregation, 60-second throttling, CLI watch option validation, same-directory lock rejection, different-directory isolation, reopening after release, and actual cross-process exclusion/recovery after a child exits without destructors. The desktop suite also passed under ASan/UBSan with `ASAN_OPTIONS=detect_leaks=0`. LeakSanitizer itself failed when enabled due to the execution environment's ptrace restriction; no leak-check success is claimed.

The changed `monitor.cpp` and `probe.cpp` compiled to objects with C++20 and `-Wall -Wextra -Wpedantic`. A fresh SQLite translation-unit compilation still fails at `sqlite3.h: No such file or directory`; full linking and `--watch` runtime verification are blocked. Xmake and Qt remain unavailable. The historical core regression result below is not a current full-suite pass.

Qt tray/desktop notification and Windows file-lock implementations are authored but uncompiled. OS notification permissions and actual display cannot be guaranteed by the Qt capability API. The supported tray/background option keeps the app running in the active desktop session only; no service, startup or system modification is installed.

### Native acceptance checks still required

1. Run `xmake run ssdhealth_tests` and `xmake run SSDHealth`. Verify normal close exits with tray preference disabled.
2. Enable close-to-tray, close the window, verify sampling continues, reopen from tray menu, and explicitly quit. Repeat on a desktop without a tray; closing must exit normally. Confirm hidden window restore if tray support disappears.
3. Enable notifications, observe an actual newly raised alert (using a safely adjusted rate threshold where telemetry exists), verify OS delivery when permitted, quiet-hour suppression, and no historical replay. Do not deliberately stress or overheat the SSD.
4. Run `xmake run ssdhealth_probe --watch --interval 2 --samples 5`; check five samples and final flush. Repeat with indefinite watch, stop via Ctrl+C. With matching dedicated `SSDHEALTH_DATA_DIR` in both processes, a second collector must fail cleanly and may start after the first stops.
5. Verify the same desktop and collector lifecycle on Windows x64, Linux x86_64 and macOS ARM64 with actual Qt 6.9.1 and device permissions.

---

## Historical release: 0.4.0

The Debian 13 x86_64 environment for this batch has GCC 14, but lacks SQLite development headers, Xmake, Qt 6 and Clang. The full fallback build stopped at:

```text
src/core/sqlite_history.cpp:2:10: fatal error: sqlite3.h: No such file or directory
```

The new independent process activity suite requires only a C++20 compiler and Linux kernel headers:

```bash
bash scripts/test_activity_linux.sh
# Live readable=3, rated=3, service-labelled=0, denied=0
# Process activity checks: 22 passed, 0 failed
```

Twenty fixture assertions cover systemd v1/v2 service association, scope rejection, nested user service membership, invalid input, observed write deltas, initial sample, pause baseline reset, counter reset, long gap, PID reuse and disappearing processes. Two additional assertions check the live first-sample state and nonempty backend diagnostics. Three readable live processes had rates on the second sample; none were in a recognised service cgroup. Live service membership was therefore not demonstrated. The modified `monitor.cpp` and `probe.cpp` translation units compiled with C++20 warnings enabled; full monitor/CLI linking was blocked by the missing SQLite headers.

The source includes Windows SCM PID association (using `EnumServicesStatusExW`) and QML pause/resume, service filtering and observed-write totals. Those paths are authored, not compiled/tested. A shared-host process can host many services; its counters remain process-level only. The monitor counts observed deltas for currently visible processes, not a complete history of every process that has exited.

The full suite now contains the prior 155 assertions plus 20 new fixture assertions. Run `xmake run ssdhealth_tests` or `bash scripts/test_core_linux.sh` with SQLite headers installed; 0.4.0 full suite results are not claimed here.

---

## Historical verification: 0.3.0 (previous environment)

### Runtime and hardware available

- Debian GNU/Linux 13 x86_64 container, GCC and Clang C++20, host `libsqlite3-dev`.
- Xmake, Qt 6 and `smartctl` unavailable in this runtime. No consumer NVMe/SATA SSD is exposed.
- Nine visible `/sys/block` entries (eight loop devices and one PMEM). Under the current sysfs path classification, PMEM is represented as virtual rather than claiming a physical NVMe/SATA SSD.
- Windows 11 Intel/AMD x64 and macOS Apple Silicon ARM64 code are **authored, not natively compiled or hardware-tested**.

## Executed checks — 0.3.0

From the source folder, the full Linux fallback verification script completed:

```bash
./scripts/test_core_linux.sh
# SSDHealth core tests: 155 passed, 0 failed
# Live probe: 9 drives; readable process I/O; unavailable SMART on virtual devices
# Independent CLI (`ssdhealth_probe --once`) ran successfully
```

The script compiles common core/Linux objects once with C++20 and SQLite, then links the unit suite, native Linux live probe, and Qt-free diagnostic probe. A prior version of the combined script redundantly compiled all sources for each binary and timed out; the rebuilt script **completed** after that change.

Additional independent compiler and memory-safety runs completed:

```bash
clang++ -std=c++20 -Wall -Wextra -Wpedantic -O0 -pthread \
  -Isrc/core -Isrc/platform/linux src/core/*.cpp src/platform/linux/*.cpp \
  tests/unit/test_main.cpp -lsqlite3 -o build/core-check/ssdhealth_tests_clang_030
./build/core-check/ssdhealth_tests_clang_030
# 155/155 passed, 0 failed

g++ -std=c++20 -Wall -Wextra -Wpedantic -O0 -g1 -fsanitize=address,undefined \
  -fno-omit-frame-pointer -pthread -Isrc/core -Isrc/platform/linux \
  src/core/*.cpp src/platform/linux/*.cpp tests/unit/test_main.cpp -lsqlite3 \
  -o build/core-check/ssdhealth_tests_san_030
ASAN_OPTIONS=detect_leaks=1 ./build/core-check/ssdhealth_tests_san_030
# 155/155 passed, 0 failed
```

The stand-alone diagnostic CLI was compiled and run on Linux:

```bash
SSDHEALTH_DATA_DIR=/tmp/ssdhealth-probe-current ./build/core-check/ssdhealth_probe --json > /tmp/ssdhealth-probe.json
# Python json.load validated the output: 9 drives, top 10 visible processes
```

## What the tests support

- Smartctl JSON parsing, SATA/NVMe and *synthetic* disabled/unsupported/USB bridge/Apple-like partial responses; privacy masking, malformed input and zero/empty health-data safeguards.
- NVMe log offsets, byte/sector conversion, exact 128-bit decimal counters and overflow handling.
- Actual Linux process and block-device enumeration, permissions and telemetry-gap semantics.
- Linux sysfs device dependency topology, transport classification, and mountinfo decoding.
- Disk counter reset/long-gap logic, raw write/read rate conversion, display-only exponential smoothing, process start identity and tree rollups.
- Configurable SQLite retention bounds, schema upgrade, rollback-safe inserts, restart persistence and hourly/daily rollups.
- Quiet-hours schedule logic (overnight, same-day, disabled, boundary cases) with persisted-alert behavior independent of presentation.

## Areas still requiring real target machines

| Area | Linux x86_64 | Windows 11 x64 | macOS ARM64 |
|---|---|---|---|
| C++ core / persistence | **Compiled and runtime-tested** | Source only | Source only |
| `ssdhealth_probe` | **Compiled/run; JSON checked** | Source only | Source only |
| Native block/process access | **Live Linux probe** | Source only | Source only |
| NVMe SMART ioctl/IOCTL | Parser/fixtures only, no device | Source only | Not supported natively |
| `smartctl` execution against SSD | Tool unavailable | Not tested | Not tested |
| Qt 6.9.1 Quick/QML GUI | Not compiled or launched | Not compiled or launched | Not compiled or launched |
| Xmake dependency resolution | Not run | Not run | Not run |
| Packaging and clean-machine startup | Not verified | Not verified | Not verified |

**Next priority:** Build `ssdhealth_tests`, `ssdhealth_probe`, `SSDHealth --diagnose` and the GUI on the user's Windows 11 x64 machine with the existing working Xmake Qt 6.9.1 setup. Capture exact compiler/runtime errors if any. Then validate real SSD health access and the same native tests on macOS ARM64 and Linux hardware. Windows service association validation, advanced tracing, scoped elevation, OS-level notifications, background collector, installer packaging/signing, APFS/Storage Spaces topology and clean-machine startup remain open tasks.

No platform-specific SMART measurement, GUI launch, installer, OS toast or cross-device per-process NAND attribution is claimed verified.
