# Third-party software and license notices

- **Qt Quick / Qt 6.9.1**: acquired via Xmake `qt6quick 6.9.1` recipe. Deployment must comply with applicable Qt licensing (LGPL/commercial terms, dynamic-linking/user relinking obligations, notices). The source ZIP does not bundle Qt libraries/plugins.
- **SQLite 3 (`sqlite3 3.53.0+400` Xmake recipe)**: SQLite source is **public domain**. The Xmake dependency recipe is available for Windows, Linux and macOS; recipe existence was verified independently, but actual package resolution was **not** run here. The source ZIP does not bundle SQLite itself; the Linux core verification used the host's installed development library.
- **smartmontools (`smartctl`)**: **not bundled**. If separately installed, SSDHealth invokes the installed external executable. smartmontools is GPL v2; bundling binaries in the future requires compliance with its licenses/source obligations. Neither smartctl nor vendor SMART libraries are redistributed in the current ZIP.
- **Operating system libraries**: Windows storage APIs; Linux kernel UAPI headers, sysfs and procfs; Apple's IOKit, DiskArbitration and libproc. These are platform-provided; no vendor libraries or binaries are bundled.

**SSDHealth's own source license has not been selected**; see `LICENSE` before distributing the project.
