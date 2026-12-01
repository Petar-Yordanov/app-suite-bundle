# Implementation and verification matrix — SSDHealth 0.7.0

| Capability | Windows 11 x64 | Linux x86_64 | macOS ARM64 |
|---|---|---|---|
| C++ core / SQLite | Source present, **not compiled** | Prior 0.3.0: 155 checks passed; 0.7.0 full build blocked by missing SQLite headers | Source present, **not compiled** |
| Qt 6.9.1 / Xmake GUI | Source present; **not run** | Source present; **not run** | Source present; **not run** |
| Physical and virtual inventory | Storage IOCTLs, untested | sysfs, **live-probed** (virtual/PMEM only); best-effort USB/SATA classification | IOKit media, untested |
| Partition/volume topology | Volume extents (dynamic/Storage Spaces partial) | sysfs slaves, major:minor mount matching, dm/LVM/md; **fixture tests** | APFS container traversal incomplete |
| Native NVMe SMART health | `StorageDeviceProtocolSpecificProperty` / log 02, **untested** | read-only NVMe admin Get Log Page, parser tested but **no hardware test** | Not implemented (public Apple interfaces limited) |
| Other SMART | Optional external `smartctl` | Optional external `smartctl` | Optional external `smartctl` (often restricted on internal Apple SSD) |
| OS block-write totals | `IOCTL_DISK_PERFORMANCE`, untested | `/sys/block/*/stat`, **live-probed** | IOBlockStorageDriver statistics when available, untested |
| Per-process I/O | `GetProcessIoCounters`, untested | `/proc/PID/io`, **live-probed** | libproc / `proc_pid_rusage`, untested |
| Process observed totals and reset | Portable core fixture-tested on Linux; OS integration untested | **22 checks passed**, including live sampling | Portable core fixture-tested on Linux; OS integration untested |
| Service membership | SCM PID mapping, uncompiled | systemd cgroups parser-tested; no live service-labelled process in environment | Not implemented |
| Service-device block counters | Not supported | cgroup v2 `io.stat`, 39 combined group/trace checks; live mount unavailable | Not supported |
| Offline disk transfer trace | ETL / TDH source, uncompiled; aggregation tested | Not supported | Not supported |
| Optional live write tracing | Bounded ETW real-time session + lifetime correlation authored, native capture unverified | Five-second bpftrace script authored; report parser/fixture tested, kernel capture unverified | Not supported |
| Persistent history/alerts | SQLite code, uncompiled target | SQLite schema 2 **tested** | SQLite code, uncompiled target |
| Standalone non-Qt diagnostics CLI and watch | Authored, not compiled | Prior 0.3.0 built/run; 0.5.0 translation unit compiled, full link blocked; option parsing tested | Authored, not compiled |
| In-app quiet-hour alert banners | Authored, QML not verified | Core policy tests; QML not verified | Authored, QML not verified |
| Per-process physical SSD attribution | Not implemented | Not implemented | Not implemented |
| Tray / desktop notifications | QtWidgets source, native verification pending | Policy-tested; Qt GUI/native notification delivery unverified | QtWidgets source, native verification pending |
| Exclusive collector lock | Windows file-handle source, uncompiled | POSIX contention and process-exit release tested | POSIX source, not target-tested |
| Persistent boot service / scoped elevation | No boot service; manual trace-only elevation documented | No boot service; manual bpftrace-only elevation documented | Not implemented |
| Packaged release / code signing | Not built | Not built | Not built |

Target OS baselines (not verified deployments): Windows 11 x64; Ubuntu 24.04+, modern Fedora x86_64; macOS 14+ Apple Silicon. Native NVMe SMART commands may require device privileges or be blocked by OS drivers or USB/RAID bridges. Generic per-process NAND write attribution is not supported and must not be inferred.

Linux kernel headers (`linux/nvme_ioctl.h`) are needed to build the native Linux NVMe fallback. SQLite source is supplied by the verified Xmake package recipe `sqlite3 3.53.0+400` (recipe existence confirmed, package download/build untested). macOS `IOBlockStorageDriver` statistics are best-effort; their absence is an explicit unavailable state.
